# ctp2-redux: upscales the graphics of your own Call to Power II
# installation for the HD display (sharp scaling 2x to 4x).
#
#   ctp2-redux-hd-setup.bat               (double-click: setup window,
#                                               ctp2-redux-hd-setup.ps1)
#   powershell -File ctp2-redux-upscale.ps1 [-Install <folder>] [-Scale 3] [-Force]
#                                               [-NoImages] [-NoVideos] [-NoTerrain] [-NoSprites] [-Status]
#                                               [-Language de|en] [-WorkDir <folder>]
#
# The scratch work (decode/upscale/encode of thousands of small pictures)
# happens in -WorkDir (default: $env:TEMP), not under the game folder, so
# it stays out of the way of the install (antivirus/OneDrive scanning it,
# etc.) and off a slow or networked game folder; only the final HD files
# are written under the game folder's redux_hires.
#
# -Status only counts what is done (lines "##STATUS bilder|videos <done> <total>")
# for the setup window, which runs the work in steps.
#
# Every upscaled picture is checked against its original (Real-ESRGAN gives
# noise on some graphics cards). A noisy one goes again; if it is still
# noise the game keeps the original there ("##ORIGINAL <step> <count>" for
# the setup window), and a new run of the step makes only those again.
# For tests, -TestNoise <regex> turns the results whose name matches into
# noise.
#
# Reads the images of the game (packages pic565.zfs/pat565.zfs and loose
# .tga files in graphics\pictures and graphics\patterns), enlarges them with
# Real-ESRGAN (model realesr-animevideov3, downloaded once from the official
# GitHub release) and writes them to ctp2_data\redux_hires\<scale>x. The
# original files are not touched; deleting redux_hires undoes everything.
# The game takes the HD version of an image when the folder for its
# scaling exists.
#
# The videos (videos\*.avi) go the same way frame by frame and become
# redux_hires\<scale>x\videos\<name>.mkv (H.264 by Windows Media Foundation,
# the sound stays). For that the script needs ffmpeg.exe next to it, built
# from the FFmpeg sources of the game (LGPL).
#
# Runs with Windows PowerShell 5.1 (part of Windows 10 and 11); the pixel
# work is done by a small C# class compiled at the start.

param(
    [string]$Install = '',
    [int]$Scale = 0,
    [switch]$Force,
    [switch]$NoImages,
    [switch]$NoVideos,
    [switch]$NoTerrain,
    [switch]$NoSprites,
    [string]$SpriteModel = 'realesrgan-x4plus',
    [string]$TerrainModel = 'realesrgan-x4plus',   # terrain: photo model (2026-10-28 comparison)
    [switch]$Status,
    [string]$Language = '',
    [string]$TestNoise = '',
    [string]$WorkDir = ''
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$EsrganUrl  = 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/realesrgan-ncnn-vulkan-20220424-windows.zip'
$EsrganExe  = 'realesrgan-ncnn-vulkan.exe'
$Model      = 'realesr-animevideov3'

# messages in German or English (default: the language of Windows)
if (-not $Language) { $Language = if ([Globalization.CultureInfo]::CurrentUICulture.TwoLetterISOLanguageName -eq 'de') { 'de' } else { 'en' } }
function L([string]$de, [string]$en) { if ($Language -eq 'en') { return $en } return $de }
function Say([string]$text) { Write-Host $text }
# for the setup window (ctp2-redux-hd-setup.ps1): part, done, total
function Progress([string]$part, [int]$done, [int]$total) { Write-Host "##FORTSCHRITT $part $done $total" }
function Fail([string]$text) { Write-Host ''; Write-Host "$(L 'FEHLER' 'ERROR'): $text" -ForegroundColor Red; exit 1 }

# --- the installation ---------------------------------------------------------
if (-not $Install) { $Install = $PSScriptRoot }
$Install = (Resolve-Path $Install).Path
$data = Join-Path $Install 'ctp2_data'
if (-not (Test-Path (Join-Path $data 'default\graphics\pictures\pic565.zfs'))) {
    Fail (L "Keine Spieldaten gefunden unter '$data'. Das Skript gehoert in den Spielordner (dort, wo ctp2_data liegt)." "No game data found in '$data'. The script belongs in the game folder (where ctp2_data is).")
}

# the program folder (working copy: ctp2_code\ctp, GOG: ctp2_program\ctp; a
# working copy with no built binary falls back to a GOG install next to it);
# its files (profile, paths) count first where the game runs (x64 in a build)
$program = $null
$programFirst = ''
foreach ($p in @('ctp2_code\ctp', 'ctp2_program\ctp')) {
    $dir = Join-Path $Install $p
    if (Test-Path (Join-Path $dir 'x64\ctp2.exe')) { $program = $dir; $programFirst = 'x64\'; break }
    elseif (Test-Path (Join-Path $dir 'ctp2.exe')) { $program = $dir; break }
}
function ProgramFile([string]$name) {
    if (-not $program) { return $null }
    foreach ($sub in @($programFirst, 'x64\', '')) {
        $path = Join-Path $program ($sub + $name)
        if (Test-Path $path) { return $path }
    }
    return $null
}

# --- the scaling --------------------------------------------------------------
function Get-ProfileScale {
    if (-not $program) { return $null }
    $path = ProgramFile 'userprofile-utf8.txt'
    if ($path) {
        $line = Select-String -Path $path -Pattern '^DisplayScale=(-?\d+)' | Select-Object -First 1
        if ($line) { return [int]$line.Matches[0].Groups[1].Value }
    }
    return $null
}

function Get-AutoScale {
    # the same rule as the game: the largest factor that leaves 1024 x 768
    $mode = Get-CimInstance Win32_VideoController | Where-Object { $_.CurrentHorizontalResolution } | Select-Object -First 1
    if (-not $mode) { return 1 }
    $w = [int]$mode.CurrentHorizontalResolution; $h = [int]$mode.CurrentVerticalResolution
    $s = 1
    while ($s -lt 4 -and [math]::Floor($w / ($s + 1)) -ge 1024 -and [math]::Floor($h / ($s + 1)) -ge 768) { $s++ }
    return $s
}

if ($Scale -le 0) {
    $profileScale = Get-ProfileScale
    if ($null -eq $profileScale -or $profileScale -eq 0) {
        $Scale = Get-AutoScale
        Say (L "Skalierung: automatisch -> $Scale-fach" "Scaling: automatic -> $($Scale)x")
    } elseif ($profileScale -lt 0) {
        Fail (L 'Die Skalierung ist im Spiel ausgeschaltet (Optionen -> Grafik). Stelle sie ein oder starte das Skript mit -Scale 2, 3 oder 4.' "Scaling is off in the game (Options -> Graphics). Turn it on or start the script with -Scale 2, 3 or 4.")
    } else {
        $Scale = $profileScale
        Say (L "Skalierung laut Spielprofil: $Scale-fach" "Scaling from the game profile: $($Scale)x")
    }
}
if ($Scale -lt 2 -or $Scale -gt 4) {
    Say (L "Bei $Scale-fach gibt es nichts hochzuskalieren (moeglich: 2, 3, 4)." "Nothing to upscale at $($Scale)x (possible: 2, 3, 4).")
    exit 0
}

# --- the language folder (localized images override default ones) -----------
# like the game: LanguageDirectory of the profile, else the 4th line of civpaths
$gameLanguage = 'english'
$path = ProgramFile 'civpaths.txt'
if ($path) {
    $lines = @(Get-Content $path | Where-Object { $_.Trim() })
    if ($lines.Count -ge 4) { $gameLanguage = $lines[3].Trim() }
}
$path = ProgramFile 'userprofile-utf8.txt'
if ($path) {
    $line = Select-String -Path $path -Pattern '^LanguageDirectory=(\S+)' | Select-Object -First 1
    if ($line) { $gameLanguage = $line.Matches[0].Groups[1].Value }
}

# --- folders --------------------------------------------------------------------
$hires   = Join-Path $data 'redux_hires'
$target  = Join-Path $hires "$($Scale)x"
$tools   = Join-Path $hires '_werkzeug'
# the scratch work, not under $Install (see the -WorkDir note above)
if (-not $WorkDir) { $WorkDir = $env:TEMP }
$workId  = ($Install -replace '[\\/:]', '_')
$work    = Join-Path $WorkDir "ctp2-redux-arbeit$workId-$($Scale)x"
$inDir   = Join-Path $work 'ein'
$outDir  = Join-Path $work 'aus'
$origDir = Join-Path $work 'original'
# left over from a cancelled run (what is done is in $target, not here); its
# batch folders would stop the next run
if (-not $Status) { Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue }
foreach ($d in @($target, $tools, $inDir, $outDir, $origDir)) {
    if ($Status -and $d -eq $target) { continue }
    New-Item -ItemType Directory -Force $d | Out-Null
}
# images the game has but that cannot be read count as done
$skippedList = Join-Path $target '_uebersprungen.txt'
# the language the images and videos were made for: localized ones differ,
# so after a change of language a part counts as not done
function MadeForOtherLanguage([string]$part) {
    $file = Join-Path $target "_sprache_$part.txt"
    if (-not (Test-Path $file)) { return $false }
    return ((Get-Content $file -TotalCount 1).Trim() -ne $gameLanguage)
}
function MarkLanguage([string]$part) {
    Set-Content -Path (Join-Path $target "_sprache_$part.txt") -Value $gameLanguage
}
$redoImages = $Force -or (MadeForOtherLanguage 'bilder')
$redoVideos = $Force -or (MadeForOtherLanguage 'videos')
$skipped = @{}
if (Test-Path $skippedList) { foreach ($n in Get-Content $skippedList) { $skipped[$n] = $true } }

# --- Real-ESRGAN, once ----------------------------------------------------------
$esrgan = Get-ChildItem -Path $tools -Recurse -Filter $EsrganExe -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $esrgan -and -not $Status) {
    Say (L 'Lade Real-ESRGAN (einmalig, ca. 45 MB) von github.com/xinntao/Real-ESRGAN ...' "Downloading Real-ESRGAN (once, about 45 MB) from github.com/xinntao/Real-ESRGAN ...")
    $zip = Join-Path $tools 'realesrgan.zip'
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        Invoke-WebRequest -Uri $EsrganUrl -OutFile $zip -UseBasicParsing
    } catch {
        Fail (L "Download fehlgeschlagen: $($_.Exception.Message)" "Download failed: $($_.Exception.Message)")
    }
    Expand-Archive -Path $zip -DestinationPath (Join-Path $tools 'realesrgan') -Force
    Remove-Item $zip
    $esrgan = Get-ChildItem -Path $tools -Recurse -Filter $EsrganExe | Select-Object -First 1
    if (-not $esrgan) { Fail (L 'Real-ESRGAN wurde nicht gefunden.' "Real-ESRGAN was not found.") }
}

# --- the pixel work (C#) --------------------------------------------------------
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;

public static class Ctp2Assets
{
    // the transparent color: magenta, black for the mouse cursors
    public static bool BlackKey = false;
    static bool IsKey(int r, int g, int b)
    {
        if (BlackKey) return r == 0 && g == 0 && b == 0;
        return r >= 248 && g <= 7 && b >= 248;
    }

    // --- reading ---------------------------------------------------------------

    // the .rim entries of a .zfs package: name -> data
    public static Dictionary<string, byte[]> ReadZfs(string path)
    {
        byte[] data = File.ReadAllBytes(path);
        int nameLen  = BitConverter.ToInt32(data, 8);
        int perTable = BitConverter.ToInt32(data, 12);
        int pos      = BitConverter.ToInt32(data, 24);
        int entrySize = nameLen + 20;
        Dictionary<string, byte[]> result = new Dictionary<string, byte[]>(StringComparer.OrdinalIgnoreCase);
        while (pos != 0)
        {
            int next = BitConverter.ToInt32(data, pos);
            int p = pos + 4;
            for (int i = 0; i < perTable; i++, p += entrySize)
            {
                int end = p;
                while (end < p + nameLen && data[end] != 0) end++;
                string name = System.Text.Encoding.GetEncoding(28591).GetString(data, p, end - p);
                int offset = BitConverter.ToInt32(data, p + nameLen);
                int size   = BitConverter.ToInt32(data, p + nameLen + 8);
                int flags  = BitConverter.ToInt32(data, p + nameLen + 16);
                if (name.Length == 0 || (flags & 1) != 0) continue;
                byte[] entry = new byte[size];
                Buffer.BlockCopy(data, offset, entry, 0, size);
                result[name] = entry;
            }
            pos = next;
        }
        return result;
    }

    // RGB pixels (r,g,b per pixel, top row first) of a RIM (16 bit 565 or 555)
    public static byte[] DecodeRim(byte[] rim, out int width, out int height)
    {
        width  = BitConverter.ToUInt16(rim, 8);
        height = BitConverter.ToUInt16(rim, 10);
        int pitch = BitConverter.ToUInt16(rim, 12);
        bool is565 = (BitConverter.ToUInt16(rim, 14) & 1) != 0;
        byte[] rgb = new byte[width * height * 3];
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++)
                Expand(BitConverter.ToUInt16(rim, 16 + y * pitch + x * 2), is565, rgb, (y * width + x) * 3);
        return rgb;
    }

    // RGB pixels of a 16 bit Targa (555), uncompressed
    public static byte[] DecodeTga(byte[] tga, out int width, out int height)
    {
        int idLength = tga[0];
        int type = tga[2];
        width  = BitConverter.ToUInt16(tga, 12);
        height = BitConverter.ToUInt16(tga, 14);
        int depth = tga[16];
        bool topDown = (tga[17] & 0x20) != 0;
        if (type != 2 || depth != 16) throw new Exception("nur unkomprimierte 16-Bit-TGAs");
        int start = 18 + idLength;
        byte[] rgb = new byte[width * height * 3];
        for (int row = 0; row < height; row++)
        {
            int y = topDown ? row : height - 1 - row;
            for (int x = 0; x < width; x++)
                Expand(BitConverter.ToUInt16(tga, start + (row * width + x) * 2), false, rgb, (y * width + x) * 3);
        }
        return rgb;
    }

    static void Expand(int p, bool is565, byte[] rgb, int i)
    {
        int r, g, b;
        if (is565) { r = (p >> 11) & 31; g = (p >> 5) & 63; b = p & 31; g = (g << 2) | (g >> 4); }
        else       { r = (p >> 10) & 31; g = (p >> 5) & 31; b = p & 31; g = (g << 3) | (g >> 2); }
        rgb[i]     = (byte)((r << 3) | (r >> 2));
        rgb[i + 1] = (byte)g;
        rgb[i + 2] = (byte)((b << 3) | (b >> 2));
    }

    // --- before the upscaling --------------------------------------------------

    // the transparent areas filled with the neighbouring colors, so the
    // upscaler does not blur magenta into the edges
    public static byte[] FillTransparent(byte[] rgb, int width, int height)
    {
        byte[] img = (byte[])rgb.Clone();
        bool[] key = new bool[width * height];
        int open = 0;
        for (int i = 0; i < key.Length; i++)
            if (IsKey(img[i * 3], img[i * 3 + 1], img[i * 3 + 2])) { key[i] = true; open++; }
        if (open == 0 || open == key.Length) return img;

        for (int pass = 0; pass < 64 && open > 0; pass++)
        {
            bool[] filled = new bool[key.Length];
            for (int y = 0; y < height; y++)
                for (int x = 0; x < width; x++)
                {
                    int i = y * width + x;
                    if (!key[i]) continue;
                    int r = 0, g = 0, b = 0, n = 0;
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++)
                        {
                            int xx = x + dx, yy = y + dy;
                            if (xx < 0 || yy < 0 || xx >= width || yy >= height) continue;
                            int j = yy * width + xx;
                            if (key[j]) continue;
                            r += img[j * 3]; g += img[j * 3 + 1]; b += img[j * 3 + 2]; n++;
                        }
                    if (n == 0) continue;
                    img[i * 3] = (byte)(r / n); img[i * 3 + 1] = (byte)(g / n); img[i * 3 + 2] = (byte)(b / n);
                    filled[i] = true;
                }
            for (int i = 0; i < key.Length; i++) if (filled[i]) { key[i] = false; open--; }
        }
        return img;
    }

    public static void SavePng(byte[] rgb, int width, int height, string path)
    {
        using (Bitmap bmp = new Bitmap(width, height, PixelFormat.Format24bppRgb))
        {
            BitmapData bd = bmp.LockBits(new Rectangle(0, 0, width, height), ImageLockMode.WriteOnly, PixelFormat.Format24bppRgb);
            byte[] row = new byte[bd.Stride];
            for (int y = 0; y < height; y++)
            {
                for (int x = 0; x < width; x++)
                {
                    int i = (y * width + x) * 3;
                    row[x * 3] = rgb[i + 2]; row[x * 3 + 1] = rgb[i + 1]; row[x * 3 + 2] = rgb[i];
                }
                Marshal.Copy(row, 0, new IntPtr(bd.Scan0.ToInt64() + (long)y * bd.Stride), bd.Stride);
            }
            bmp.UnlockBits(bd);
            bmp.Save(path, ImageFormat.Png);
        }
    }

    public const string MaskSuffix = "__maske";

    // the original (with the transparent areas) and the image for the
    // upscaler; with transparent areas also their mask (white = visible),
    // which goes through the upscaler too: it turns the pixel steps of the
    // outlines into clean lines
    public static void Export(byte[] rgb, int width, int height, string name, string inDir, string origDir)
    {
        SavePng(rgb, width, height, Path.Combine(origDir, name + ".png"));
        SavePng(FillTransparent(rgb, width, height), width, height, Path.Combine(inDir, name + ".png"));

        byte[] mask = new byte[rgb.Length];
        bool anyKey = false, anyVisible = false;
        for (int i = 0; i < width * height; i++)
        {
            bool key = IsKey(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2]);
            byte v = key ? (byte)0 : (byte)255;
            mask[i * 3] = v; mask[i * 3 + 1] = v; mask[i * 3 + 2] = v;
            if (key) anyKey = true; else anyVisible = true;
        }
        if (anyKey && anyVisible)
            SavePng(mask, width, height, Path.Combine(inDir, name + MaskSuffix + ".png"));
    }

    // --- after the upscaling ---------------------------------------------------

    public static byte[] LoadPng(string path, out int width, out int height)
    {
        using (Bitmap src = new Bitmap(path))
        using (Bitmap bmp = src.Clone(new Rectangle(0, 0, src.Width, src.Height), PixelFormat.Format24bppRgb))
        {
            width = bmp.Width; height = bmp.Height;
            BitmapData bd = bmp.LockBits(new Rectangle(0, 0, width, height), ImageLockMode.ReadOnly, PixelFormat.Format24bppRgb);
            byte[] rgb = new byte[width * height * 3];
            byte[] row = new byte[bd.Stride];
            for (int y = 0; y < height; y++)
            {
                Marshal.Copy(new IntPtr(bd.Scan0.ToInt64() + (long)y * bd.Stride), row, 0, bd.Stride);
                for (int x = 0; x < width; x++)
                {
                    int i = (y * width + x) * 3;
                    rgb[i] = row[x * 3 + 2]; rgb[i + 1] = row[x * 3 + 1]; rgb[i + 2] = row[x * 3];
                }
            }
            bmp.UnlockBits(bd);
            return rgb;
        }
    }

    // Catmull-Rom weight
    static double Cubic(double t)
    {
        t = Math.Abs(t);
        if (t < 1) return 1.5 * t * t * t - 2.5 * t * t + 1;
        if (t < 2) return -0.5 * t * t * t + 2.5 * t * t - 4 * t + 2;
        return 0;
    }

    // the transparent areas at the new size: the mask of the original sampled
    // smoothly and cut at one half, so round edges follow the shape instead
    // of the pixel steps of the original
    static bool[] ScaleMask(byte[] orig, int ow, int oh, int scale)
    {
        double[] opaque = new double[ow * oh];
        for (int i = 0; i < opaque.Length; i++)
            opaque[i] = IsKey(orig[i * 3], orig[i * 3 + 1], orig[i * 3 + 2]) ? 0 : 1;

        int tw = ow * scale, th = oh * scale;
        bool[] key = new bool[tw * th];
        for (int y = 0; y < th; y++)
        {
            double sy = (y + 0.5) / scale - 0.5;
            int iy = (int)Math.Floor(sy);
            for (int x = 0; x < tw; x++)
            {
                double sx = (x + 0.5) / scale - 0.5;
                int ix = (int)Math.Floor(sx);
                double sum = 0, weight = 0;
                for (int dy = -1; dy <= 2; dy++)
                {
                    int yy = Math.Min(Math.Max(iy + dy, 0), oh - 1);
                    double wy = Cubic(sy - (iy + dy));
                    for (int dx = -1; dx <= 2; dx++)
                    {
                        int xx = Math.Min(Math.Max(ix + dx, 0), ow - 1);
                        double wgt = wy * Cubic(sx - (ix + dx));
                        sum += wgt * opaque[yy * ow + xx];
                        weight += wgt;
                    }
                }
                key[y * tw + x] = sum / weight < 0.5;
            }
        }
        return key;
    }

    // Real-ESRGAN sometimes gives noise instead of a picture (seen on a
    // player's graphics card: the window patterns turned into colored
    // stripes). The upscaled image, made small again, is compared with the
    // visible pixels of the original. Measured on all 2412 interface images
    // at 2x: a real result keeps their brightness (mean difference at most 33
    // of 255) and their structure (correlation at least 0.84); noise keeps
    // neither (difference around 80, correlation between -0.3 and 0.3). A
    // nearly even picture has no structure to compare; it must stay even at
    // the new size (spread of the brightness grew by at most 9 there, by
    // more than 700 with stripes).
    static double Luma(byte[] p, int i) { return 0.3 * p[i] + 0.6 * p[i + 1] + 0.1 * p[i + 2]; }
    public static bool IsNoise(byte[] up, byte[] orig, int ow, int oh, int s)
    {
        int w = ow * s;
        double diff = 0, sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0, su = 0, suu = 0;
        int n = 0;
        for (int y = 0; y < oh; y++)
            for (int x = 0; x < ow; x++)
            {
                int i = (y * ow + x) * 3;
                if (IsKey(orig[i], orig[i + 1], orig[i + 2])) continue;
                double b = 0;
                for (int dy = 0; dy < s; dy++)
                    for (int dx = 0; dx < s; dx++)
                    {
                        double l = Luma(up, ((y * s + dy) * w + x * s + dx) * 3);
                        su += l; suu += l * l; b += l;
                    }
                b /= s * s;
                for (int c = 0; c < 3; c++)
                {
                    int v = 0;
                    for (int dy = 0; dy < s; dy++)
                        for (int dx = 0; dx < s; dx++)
                            v += up[((y * s + dy) * w + x * s + dx) * 3 + c];
                    diff += Math.Abs(v / (s * s) - orig[i + c]);
                }
                double a = Luma(orig, i);
                sa += a; sb += b; saa += a * a; sbb += b * b; sab += a * b;
                n++;
            }
        if (n == 0) return false;
        if (diff / (3.0 * n) > 40) return true;
        double va = saa / n - (sa / n) * (sa / n), vb = sbb / n - (sb / n) * (sb / n);
        if (va >= 64)
            return vb < 1e-9 || (sab / n - (sa / n) * (sb / n)) / Math.Sqrt(va * vb) < 0.5;
        int m = n * s * s;
        return suu / m - (su / m) * (su / m) > va + 200;
    }

    // the upscaled image with the transparent areas of the original as a
    // 16 bit Targa (555) for the game; false (and nothing written) when the
    // upscaled image is noise
    public static bool Import(string upscaled, string original, int scale, string tgaPath)
    {
        int w, h, ow, oh;
        byte[] up = LoadPng(upscaled, out w, out h);
        byte[] orig = LoadPng(original, out ow, out oh);
        int tw = ow * scale, th = oh * scale;
        if (w != tw || h != th) throw new Exception("unerwartete Groesse " + w + "x" + h);
        if (IsNoise(up, orig, ow, oh, scale)) return false;

        // the transparent areas: the upscaled mask cut at one half, else
        // the mask of the original sampled smoothly
        bool[] key;
        string maskPath = Path.Combine(Path.GetDirectoryName(upscaled),
                                       Path.GetFileNameWithoutExtension(upscaled) + MaskSuffix + ".png");
        int mw = 0, mh = 0;
        byte[] mask = File.Exists(maskPath) ? LoadPng(maskPath, out mw, out mh) : null;
        if (mask != null && mw == tw && mh == th)
        {
            key = new bool[tw * th];
            for (int i = 0; i < key.Length; i++) key[i] = mask[i * 3 + 1] < 128;
        }
        else
            key = ScaleMask(orig, ow, oh, scale);

        byte[] tga = new byte[18 + tw * th * 2];
        tga[2] = 2;
        BitConverter.GetBytes((ushort)tw).CopyTo(tga, 12);
        BitConverter.GetBytes((ushort)th).CopyTo(tga, 14);
        tga[16] = 16;
        tga[17] = 0;      // bottom row first, as the game reads them
        for (int y = 0; y < th; y++)
            for (int x = 0; x < tw; x++)
            {
                int p;
                if (key[y * tw + x])
                    p = BlackKey ? 0 : (31 << 10) | 31;
                else
                {
                    int i = (y * tw + x) * 3;
                    p = ((up[i] >> 3) << 10) | ((up[i + 1] >> 3) << 5) | (up[i + 2] >> 3);
                    // keep upscaled pixels from turning into the transparent color
                    if (!BlackKey && p == ((31 << 10) | 31)) p = (31 << 10) | 30;
                    if (BlackKey && p == 0) p = (1 << 10) | (1 << 5) | 1;
                }
                BitConverter.GetBytes((ushort)p).CopyTo(tga, 18 + ((th - 1 - y) * tw + x) * 2);
            }
        File.WriteAllBytes(tgaPath, tga);
        return true;
    }

    // the video frames (origDir\*.bmp) whose upscaled picture, made small
    // again by ffmpeg (smallDir\*.bmp), came out as noise
    public static List<string> NoisyFrames(string origDir, string smallDir)
    {
        List<string> noisy = new List<string>();
        BlackKey = false;
        foreach (string path in Directory.GetFiles(origDir, "*.png"))
        {
            string small = Path.Combine(smallDir, Path.GetFileNameWithoutExtension(path) + ".bmp");
            if (!File.Exists(small)) continue;
            int w, h, sw, sh;
            byte[] orig = LoadPng(path, out w, out h);
            byte[] up = LoadPng(small, out sw, out sh);
            if (w == sw && h == sh && IsNoise(up, orig, w, h, 1)) noisy.Add(Path.GetFileNameWithoutExtension(path));
        }
        return noisy;
    }

    // for tests: a picture of the same size full of noise (.bmp or .png)
    public static void NoisePng(string source, string target)
    {
        int w, h;
        LoadPng(source, out w, out h);
        byte[] noise = new byte[w * h * 3];
        new Random(w * 7919 + h).NextBytes(noise);
        if (!target.EndsWith(".bmp", StringComparison.OrdinalIgnoreCase)) { SavePng(noise, w, h, target); return; }
        string png = target + ".png";
        SavePng(noise, w, h, png);
        using (Bitmap b = new Bitmap(png)) b.Save(target, ImageFormat.Bmp);
        File.Delete(png);
    }
}

// The terrain of the map (gtset565.til): base tiles, transitions, hats,
// rivers and improvements, exported for the upscaler and taken back into
// the in-memory format of the game (see TileSet::ScaleUp).
public static class Ctp2Tiles
{
    const int W = 94, H = 48, GRID = 72;
    const int Diamond = 2304;   // pixels of the tile diamond
    const int Transitions = 4;
    // kinds of the pixels of an overlay
    const byte Clear = 0, Copy = 1, Shadow = 2, Colorize = 3;

    class Overlay { public int Start, End; public byte[] Kind; public ushort[] Color; }

    static byte[] data;
    static List<int> baseNums = new List<int>();
    static Dictionary<int, ushort[]> bases = new Dictionary<int, ushort[]>();
    static List<int[]> transKeys = new List<int[]>();          // from, to, k
    static List<ushort[]> transData = new List<ushort[]>();
    static Dictionary<string, Overlay> overlays = new Dictionary<string, Overlay>();
    static int[][] layout = new int[Transitions][];            // stream index per diamond pixel

    static int Start(int y) { return y < 24 ? 2 * (23 - y) : 2 * (y - 24); }

    static ushort U16(int p) { return BitConverter.ToUInt16(data, p); }

    static ushort[] Words(int p, int count)
    {
        ushort[] w = new ushort[count];
        for (int i = 0; i < count; i++) w[i] = U16(p + 2 * i);
        return w;
    }

    // the kinds and colors of a tile image (RLE as in tileutils_EncodeTile16)
    static Overlay DecodeOverlay(int p)
    {
        Overlay o = new Overlay();
        o.Start = U16(p); o.End = U16(p + 2);
        int rows = o.End - o.Start + 1;
        int table = p + 4, rowsData = table + 2 * rows;
        o.Kind = new byte[(o.End + 1) * W];
        o.Color = new ushort[(o.End + 1) * W];
        for (int j = 0; j < rows; j++)
        {
            ushort offset = U16(table + 2 * j);
            if (offset == 0xFFFF) continue;
            int q = rowsData + 2 * offset, x = 0, y = o.Start + j;
            ushort tag;
            do
            {
                tag = U16(q); q += 2;
                int kind = (tag >> 8) & 0xF, len = tag & 0xFF;
                for (int i = 0; i < len; i++, x++)
                {
                    if (x >= W) { if (kind == 0xC) q += 2; continue; }
                    int at = y * W + x;
                    if (kind == 0xC) { o.Kind[at] = Copy; o.Color[at] = U16(q); q += 2; }
                    else if (kind == 0xD) o.Kind[at] = Shadow;
                    else if (kind == 0xB) o.Kind[at] = Colorize;
                }
            } while ((tag & 0xF000) == 0);
        }
        return o;
    }

    public static int Load(string path)
    {
        data = File.ReadAllBytes(path);
        int p = 0;
        int transforms = U16(p); p += 2 + transforms * 15 * 2;
        int tcount = BitConverter.ToInt32(data, p); int tsize = BitConverter.ToInt32(data, p + 4); p += 8;
        for (int i = 0; i < tcount; i++)
        {
            int from = (short)U16(p), to = (short)U16(p + 2); p += 4;
            for (int k = 0; k < Transitions; k++, p += tsize)
            {
                transKeys.Add(new int[] { from, to, k });
                transData.Add(Words(p, tsize / 2));
            }
        }
        int nbase = BitConverter.ToInt32(data, p); p += 4;
        for (int i = 0; i < nbase; i++)
        {
            int num = U16(p); int tlen = U16(p + 4); p += 6;
            if (tlen == 2 * Diamond) { baseNums.Add(num); bases[num] = Words(p, tlen / 2); }
            p += tlen;
            int hlen = U16(p); p += 2;
            if (hlen > 0) overlays["hat_" + num] = DecodeOverlay(p);
            p += hlen;
        }
        int rivers = U16(p); p += 2;
        for (int i = 0; i < rivers; i++)
        {
            p += 20;
            int len = BitConverter.ToInt32(data, p); p += 4;
            if (len > 0) overlays["riv_" + i] = DecodeOverlay(p);
            p += len;
        }
        int improvements = U16(p); p += 2;
        for (int i = 0; i < improvements; i++)
        {
            int num = U16(p); int len = BitConverter.ToInt32(data, p + 2); p += 6;
            if (len > 0) overlays["imp_" + num] = DecodeOverlay(p);
            p += len;
        }

        // the stream layout of each transition: the same 352 pixels in every tile
        foreach (int num in baseNums)
        {
            ushort[] tile = bases[num];
            for (int k = 0; k < Transitions; k++)
            {
                if (layout[k] != null) continue;
                int[] index = new int[W * H];
                int n = 0, i = 0;
                for (int y = 0; y < H; y++)
                    for (int x = 0; x < W; x++)
                    {
                        index[y * W + x] = -1;
                        bool inside = x >= Start(y) && x < W - Start(y);
                        if (inside && tile[i++] == k) index[y * W + x] = n++;
                    }
                if (n >= 100) layout[k] = index;
            }
        }
        return baseNums.Count + transData.Count + overlays.Count;
    }

    static readonly byte[] Magenta = { 255, 0, 255 };

    static void Put(byte[] rgb, int at, ushort color)
    {
        int r = (color >> 11) & 31, g = (color >> 5) & 63, b = color & 31;
        rgb[at * 3] = (byte)((r << 3) | (r >> 2));
        rgb[at * 3 + 1] = (byte)((g << 2) | (g >> 4));
        rgb[at * 3 + 2] = (byte)((b << 3) | (b >> 2));
    }

    static void Fill(byte[] rgb)
    {
        for (int i = 0; i < rgb.Length; i += 3) { rgb[i] = 255; rgb[i + 1] = 0; rgb[i + 2] = 255; }
    }

    // the parts as exported (unknown pixels magenta), to check the upscaled
    // ones against
    static Dictionary<string, byte[]> origs = new Dictionary<string, byte[]>();

    static void SaveFilled(byte[] rgb, int w, int h, string path)
    {
        Ctp2Assets.BlackKey = false;
        origs[Path.GetFileNameWithoutExtension(path)] = rgb;
        Ctp2Assets.SavePng(Ctp2Assets.FillTransparent(rgb, w, h), w, h, path);
    }

    // the images for the upscaler (unknown pixels filled from the neighbours,
    // so the diamonds get no dark fringes)
    public static void Export(string dir)
    {
        foreach (int num in baseNums)
        {
            byte[] rgb = new byte[W * H * 3]; Fill(rgb);
            ushort[] tile = bases[num];
            int i = 0;
            for (int y = 0; y < H; y++)
                for (int x = Start(y); x < W - Start(y); x++, i++)
                    if (tile[i] >= 4) Put(rgb, y * W + x, tile[i]);
            SaveFilled(rgb, W, H, Path.Combine(dir, "t_base_" + num + ".png"));
        }
        for (int t = 0; t < transData.Count; t++)
        {
            int k = transKeys[t][2];
            if (layout[k] == null) continue;
            byte[] rgb = new byte[W * H * 3]; Fill(rgb);
            ushort[] stream = transData[t];
            for (int at = 0; at < W * H; at++)
                if (layout[k][at] >= 0 && layout[k][at] < stream.Length) Put(rgb, at, stream[layout[k][at]]);
            SaveFilled(rgb, W, H, Path.Combine(dir, "t_tr_" + t + ".png"));
        }
        foreach (KeyValuePair<string, Overlay> e in overlays)
        {
            Overlay o = e.Value;
            int h = o.End + 1;
            byte[] rgb = new byte[W * h * 3]; Fill(rgb);
            byte[] mask = new byte[W * h * 3];
            bool any = false;
            for (int at = 0; at < W * h; at++)
                if (o.Kind[at] == Copy) { Put(rgb, at, o.Color[at]); mask[at * 3] = mask[at * 3 + 1] = mask[at * 3 + 2] = 255; any = true; }
            if (!any) continue;
            SaveFilled(rgb, W, h, Path.Combine(dir, "t_" + e.Key + ".png"));
            Ctp2Assets.SavePng(mask, W, h, Path.Combine(dir, "t_" + e.Key + Ctp2Assets.MaskSuffix + ".png"));
        }
    }

    static ushort To565(byte[] rgb, int at)
    {
        int r = rgb[at * 3] >> 3, g = rgb[at * 3 + 1] >> 2, b = rgb[at * 3 + 2] >> 3;
        return (ushort)((r << 11) | (g << 5) | b);
    }

    static byte[] Upscaled(string dir, string name, int w, int h)
    {
        string path = Path.Combine(dir, name + ".png");
        if (!File.Exists(path)) return null;
        int uw, uh;
        byte[] rgb = Ctp2Assets.LoadPng(path, out uw, out uh);
        return (uw == w && uh == h) ? rgb : null;
    }

    static List<byte[]> records = new List<byte[]>();
    static HashSet<string> collected = new HashSet<string>();
    // the parts that came out as noise (without them the game shows the original)
    public static List<string> Failed = new List<string>();

    // the upscaled part, or NULL when it is missing or noise
    static byte[] Taken(string dir, string name, int w, int h, int s)
    {
        if (collected.Contains(name)) return null;
        byte[] up = Upscaled(dir, name, w, h);
        if (up == null) return null;
        byte[] orig;
        Ctp2Assets.BlackKey = false;
        if (origs.TryGetValue(name, out orig) && Ctp2Assets.IsNoise(up, orig, w / s, h / s, s)) { Failed.Add(name); return null; }
        collected.Add(name);
        return up;
    }

    static void Record(int type, int k, int a, int b, List<ushort> words)
    {
        byte[] r = new byte[10 + words.Count * 2];
        r[0] = (byte)type; r[1] = (byte)k;
        BitConverter.GetBytes((ushort)a).CopyTo(r, 2);
        BitConverter.GetBytes((ushort)b).CopyTo(r, 4);
        BitConverter.GetBytes(words.Count).CopyTo(r, 6);
        for (int i = 0; i < words.Count; i++) BitConverter.GetBytes(words[i]).CopyTo(r, 10 + 2 * i);
        records.Add(r);
    }

    // a tile image in the RLE of the game: rows encoded once each, runs of
    // at most 255, the last one marked as end of line; NULL when too large
    static List<ushort> EncodeOverlay(byte[] kind, ushort[] color, int w, int start, int end)
    {
        List<ushort> offsets = new List<ushort>(), runs = new List<ushort>();
        for (int y = start; y <= end; y++)
        {
            bool empty = true;
            for (int x = 0; x < w; x++) if (kind[y * w + x] != Clear) { empty = false; break; }
            if (empty) { offsets.Add(0xFFFF); continue; }
            if (runs.Count >= 0xFFFF) return null;
            offsets.Add((ushort)runs.Count);
            int xx = 0, last = 0;
            while (xx < w)
            {
                byte k = kind[y * w + xx];
                int len = 1;
                while (xx + len < w && kind[y * w + xx + len] == k && len < 255) len++;
                int id = k == Copy ? 0xC : k == Shadow ? 0xD : k == Colorize ? 0xB : 0xA;
                last = runs.Count;
                runs.Add((ushort)((id << 8) | len));
                if (k == Copy) for (int i = 0; i < len; i++) runs.Add(color[y * w + xx + i]);
                xx += len;
            }
            runs[last] = (ushort)(runs[last] | 0xE000);
        }
        if (runs.Count > 0xFFFF) return null;
        List<ushort> words = new List<ushort>();
        words.Add((ushort)start); words.Add((ushort)end);
        words.AddRange(offsets); words.AddRange(runs);
        return words;
    }

    // the upscaled images in the format of the game, as one file
    // the upscaled images from factor 'from' down to factor 's' (bicubic)
    public static void Resize(string dir, int s, int from)
    {
        foreach (string path in Directory.GetFiles(dir, "*.png"))
        {
            using (Bitmap src = new Bitmap(path))
            using (Bitmap dst = new Bitmap(src.Width * s / from, src.Height * s / from, PixelFormat.Format24bppRgb))
            {
                using (Graphics g = Graphics.FromImage(dst))
                {
                    g.InterpolationMode = System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
                    g.PixelOffsetMode = System.Drawing.Drawing2D.PixelOffsetMode.HighQuality;
                    using (ImageAttributes edges = new ImageAttributes())
                    {
                        edges.SetWrapMode(System.Drawing.Drawing2D.WrapMode.TileFlipXY);
                        g.DrawImage(src, new Rectangle(0, 0, dst.Width, dst.Height), 0, 0, src.Width, src.Height, GraphicsUnit.Pixel, edges);
                    }
                }
                src.Dispose();
                dst.Save(path, ImageFormat.Png);
            }
        }
    }

    // takes the upscaled parts of dir that are not in yet; returns how many
    // came in (the noisy ones are in Failed)
    public static int Collect(string dir, int s)
    {
        Failed.Clear();
        int before = records.Count;
        int ws = W * s, hs = H * s;
        foreach (int num in baseNums)
        {
            byte[] up = Taken(dir, "t_base_" + num, ws, hs, s);
            if (up == null) continue;
            ushort[] tile = bases[num];
            // the source pixel of every diamond position
            int[] srcIndex = new int[W * H];
            int i = 0;
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                    srcIndex[y * W + x] = (x >= Start(y) && x < W - Start(y)) ? i++ : -1;
            List<ushort> words = new List<ushort>();
            for (int y = 0; y < hs; y++)
            {
                int st = s * Start(y / s);
                for (int x = st; x < ws - st; x++)
                {
                    ushort src = tile[srcIndex[(y / s) * W + x / s]];
                    if (src < 4) { words.Add(src); continue; }   // transition marker
                    ushort c = To565(up, y * ws + x);
                    words.Add(c < 4 ? (ushort)4 : c);
                }
            }
            Record(1, 0, num, 0, words);
        }
        for (int t = 0; t < transData.Count; t++)
        {
            int k = transKeys[t][2];
            if (layout[k] == null) continue;
            byte[] up = Taken(dir, "t_tr_" + t, ws, hs, s);
            if (up == null) continue;
            List<ushort> words = new List<ushort>();
            for (int y = 0; y < hs; y++)
            {
                int st = s * Start(y / s);
                for (int x = st; x < ws - st; x++)
                    if (layout[k][(y / s) * W + x / s] >= 0) words.Add(To565(up, y * ws + x));
            }
            Record(2, k, transKeys[t][0], transKeys[t][1], words);
        }
        foreach (KeyValuePair<string, Overlay> e in overlays)
        {
            Overlay o = e.Value;
            int h = o.End + 1;
            byte[] up = Taken(dir, "t_" + e.Key, ws, h * s, s);
            if (up == null) continue;
            byte[] mask = Upscaled(dir, "t_" + e.Key + Ctp2Assets.MaskSuffix, ws, h * s);
            byte[] kind = new byte[ws * h * s];
            ushort[] color = new ushort[ws * h * s];
            for (int y = 0; y < h * s; y++)
                for (int x = 0; x < ws; x++)
                {
                    int at = y * ws + x;
                    byte src = o.Kind[(y / s) * W + x / s];
                    // what the original shows stays (the mask loses thin parts, such as
                    // the edges of hats along the diamond)
                    bool visible = src == Copy || (mask != null && mask[at * 3 + 1] >= 128);
                    if (visible) { kind[at] = Copy; color[at] = To565(up, at); }
                    else if (src == Shadow || src == Colorize) kind[at] = src;
                }
            List<ushort> words = EncodeOverlay(kind, color, ws, o.Start * s, o.End * s + s - 1);
            if (words == null) continue;
            string[] parts = e.Key.Split('_');
            int type = parts[0] == "hat" ? 3 : parts[0] == "riv" ? 4 : 5;
            Record(type, 0, int.Parse(parts[1]), 0, words);
        }
        return records.Count - before;
    }

    // the collected parts as one file; returns their number
    public static int Write(int s, string target)
    {
        using (FileStream f = File.Create(target))
        {
            byte[] head = new byte[16];
            System.Text.Encoding.ASCII.GetBytes("CTPHDT1").CopyTo(head, 0);
            BitConverter.GetBytes(s).CopyTo(head, 8);
            BitConverter.GetBytes(records.Count).CopyTo(head, 12);
            f.Write(head, 0, head.Length);
            foreach (byte[] r in records) f.Write(r, 0, r.Length);
        }
        return records.Count;
    }
}

// The sprites of the map (units, cities, goods, effects): the game exports
// every frame as a 32 bit Targa named after the hash of its data (ctp2
// spriteexport:<folder>, alpha 255 copy, 1-254 feathered, 0 transparent,
// shadow alpha 0 with magenta); they come back in the sprite RLE of the game
// in one file with an index (see spriteutils_HDFrame).
public static class Ctp2Sprites
{
    class Frame { public int W, H; public byte[] Bgra; }

    static Frame ReadTga(string path)
    {
        byte[] t = File.ReadAllBytes(path);
        Frame f = new Frame();
        f.W = BitConverter.ToUInt16(t, 12); f.H = BitConverter.ToUInt16(t, 14);
        bool topDown = (t[17] & 0x20) != 0;
        f.Bgra = new byte[f.W * f.H * 4];
        for (int row = 0; row < f.H; row++)
        {
            int y = topDown ? row : f.H - 1 - row;
            Buffer.BlockCopy(t, 18 + row * f.W * 4, f.Bgra, y * f.W * 4, f.W * 4);
        }
        return f;
    }

    static bool IsShadow(Frame f, int i) { return f.Bgra[i * 4 + 3] == 0 && f.Bgra[i * 4] == 255 && f.Bgra[i * 4 + 1] == 0 && f.Bgra[i * 4 + 2] == 255; }

    // the color image (transparent and shadow filled from the neighbours) and
    // the coverage mask for the upscaler; only the frames named in 'only'
    // unless it is NULL; returns the number of frames
    public static int Export(string tgaDir, string pngDir, string[] only)
    {
        HashSet<string> wanted = only == null ? null : new HashSet<string>(only, StringComparer.OrdinalIgnoreCase);
        int n = 0;
        foreach (string path in Directory.GetFiles(tgaDir, "*.tga"))
        {
            if (wanted != null && !wanted.Contains(Path.GetFileNameWithoutExtension(path))) continue;
            Frame f = ReadTga(path);
            byte[] rgb = new byte[f.W * f.H * 3];
            byte[] mask = new byte[f.W * f.H * 3];
            for (int i = 0; i < f.W * f.H; i++)
            {
                byte a = f.Bgra[i * 4 + 3];
                if (a == 0) { rgb[i * 3] = 255; rgb[i * 3 + 1] = 0; rgb[i * 3 + 2] = 255; }
                else { rgb[i * 3] = f.Bgra[i * 4 + 2]; rgb[i * 3 + 1] = f.Bgra[i * 4 + 1]; rgb[i * 3 + 2] = f.Bgra[i * 4]; }
                mask[i * 3] = mask[i * 3 + 1] = mask[i * 3 + 2] = a;
            }
            string name = Path.GetFileNameWithoutExtension(path);
            Ctp2Assets.BlackKey = false;
            Ctp2Assets.SavePng(Ctp2Assets.FillTransparent(rgb, f.W, f.H), f.W, f.H, Path.Combine(pngDir, name + ".png"));
            Ctp2Assets.SavePng(mask, f.W, f.H, Path.Combine(pngDir, name + Ctp2Assets.MaskSuffix + ".png"));
            n++;
        }
        return n;
    }

    static ushort To565(byte[] rgb, int i)
    {
        int r = rgb[i * 3] >> 3, g = rgb[i * 3 + 1] >> 2, b = rgb[i * 3 + 2] >> 3;
        ushort p = (ushort)((r << 11) | (g << 5) | b);
        return p == 0 ? (ushort)1 : p;   // 0 is the chroma key of the game
    }

    // a frame in the sprite RLE: rows once each, runs of at most 255, a
    // marked empty run at the end of every row (the draw functions stop
    // there); NULL when it is too large for the 16 bit offsets
    static List<ushort> Encode(byte[] kind, byte[] alpha, ushort[] color, int w, int h)
    {
        const byte Clear = 0, Copy = 1, Feather = 2, Shadow = 3;
        List<ushort> table = new List<ushort>(), runs = new List<ushort>();
        for (int y = 0; y < h; y++)
        {
            bool empty = true;
            for (int x = 0; x < w; x++) if (kind[y * w + x] != Clear) { empty = false; break; }
            if (empty) { table.Add(0xFFFF); continue; }
            if (runs.Count >= 0xFFFF) return null;
            table.Add((ushort)runs.Count);
            int xx = 0;
            while (xx < w)
            {
                byte k = kind[y * w + xx];
                if (k == Feather)
                {
                    runs.Add((ushort)((0xF << 8) | alpha[y * w + xx]));
                    runs.Add(color[y * w + xx]);
                    xx++;
                    continue;
                }
                int len = 1;
                while (xx + len < w && kind[y * w + xx + len] == k && len < 255) len++;
                int id = k == Copy ? 0xC : k == Shadow ? 0xE : 0xA;
                runs.Add((ushort)((id << 8) | len));
                if (k == Copy) for (int i = 0; i < len; i++) runs.Add(color[y * w + xx + i]);
                xx += len;
            }
            runs.Add((ushort)((0xF0 | 0xA) << 8));
        }
        if (runs.Count > 0xFFFF) return null;
        List<ushort> words = new List<ushort>();
        words.Add((ushort)h);
        words.AddRange(table);
        words.AddRange(runs);
        return words;
    }

    static List<ulong> hashes = new List<ulong>();
    static List<List<ushort>> frames = new List<List<ushort>>();
    static HashSet<string> collected = new HashSet<string>();
    // the frames whose upscaled picture does not match the original (noise)
    public static List<string> Failed = new List<string>();
    // the frames too large for the 16 bit offsets of the game (they stay
    // enlarged; no fault of the upscaler)
    public static int TooLarge = 0;

    // the frames of an existing file, so a new run only adds the missing
    // ones; returns their number
    public static int Load(string target)
    {
        byte[] d = File.ReadAllBytes(target);
        if (d.Length < 16 || System.Text.Encoding.ASCII.GetString(d, 0, 7) != "CTPHDS1") return 0;
        int count = BitConverter.ToInt32(d, 12);
        for (int i = 0; i < count; i++)
        {
            int entry = 16 + 16 * i;
            ulong hash = BitConverter.ToUInt64(d, entry);
            long offset = BitConverter.ToUInt32(d, entry + 8);
            int words = (int)BitConverter.ToUInt32(d, entry + 12);
            List<ushort> w = new List<ushort>(words);
            for (int k = 0; k < words; k++) w.Add(BitConverter.ToUInt16(d, (int)(offset + 2 * k)));
            hashes.Add(hash);
            frames.Add(w);
            collected.Add(hash.ToString("x16"));
        }
        return count;
    }

    // the original frame with its transparent pixels magenta (Ctp2Assets.IsNoise)
    static byte[] Original(Frame f)
    {
        byte[] rgb = new byte[f.W * f.H * 3];
        for (int i = 0; i < f.W * f.H; i++)
        {
            if (f.Bgra[i * 4 + 3] == 0) { rgb[i * 3] = 255; rgb[i * 3 + 1] = 0; rgb[i * 3 + 2] = 255; }
            else { rgb[i * 3] = f.Bgra[i * 4 + 2]; rgb[i * 3 + 1] = f.Bgra[i * 4 + 1]; rgb[i * 3 + 2] = f.Bgra[i * 4]; }
        }
        return rgb;
    }

    // takes the upscaled frames of upDir; returns how many came in
    public static int Collect(string tgaDir, string upDir, int s)
    {
        int added = 0;
        Failed.Clear();
        foreach (string path in Directory.GetFiles(tgaDir, "*.tga"))
        {
            string name = Path.GetFileNameWithoutExtension(path);
            if (collected.Contains(name)) continue;
            string upPath = Path.Combine(upDir, name + ".png"), maskPath = Path.Combine(upDir, name + Ctp2Assets.MaskSuffix + ".png");
            if (!File.Exists(upPath) || !File.Exists(maskPath)) continue;
            Frame f = ReadTga(path);
            int w = f.W * s, h = f.H * s, uw, uh, mw, mh;
            byte[] up = Ctp2Assets.LoadPng(upPath, out uw, out uh);
            byte[] mask = Ctp2Assets.LoadPng(maskPath, out mw, out mh);
            if (uw != w || uh != h || mw != w || mh != h) continue;
            Ctp2Assets.BlackKey = false;
            if (Ctp2Assets.IsNoise(up, Original(f), f.W, f.H, s)) { Failed.Add(name); continue; }

            byte[] kind = new byte[w * h], alpha = new byte[w * h];
            ushort[] color = new ushort[w * h];
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                {
                    int i = y * w + x, src = (y / s) * f.W + x / s;
                    int m = mask[i * 3 + 1];
                    if (m >= 240) { kind[i] = 1; color[i] = To565(up, i); }
                    else if (m >= 16) { kind[i] = 2; alpha[i] = (byte)m; color[i] = To565(up, i); }
                    else if (IsShadow(f, src)) kind[i] = 3;
                }
            List<ushort> words = Encode(kind, alpha, color, w, h);
            if (words == null) { TooLarge++; collected.Add(name); continue; }
            hashes.Add(Convert.ToUInt64(name, 16));
            frames.Add(words);
            collected.Add(name);
            added++;
        }
        return added;
    }

    // the collected frames into one file: header, index (hash, offset,
    // words), data; returns the number of frames
    public static int Write(int s, string target)
    {
        using (FileStream file = File.Create(target))
        {
            byte[] head = new byte[16];
            System.Text.Encoding.ASCII.GetBytes("CTPHDS1").CopyTo(head, 0);
            BitConverter.GetBytes(s).CopyTo(head, 8);
            BitConverter.GetBytes(frames.Count).CopyTo(head, 12);
            file.Write(head, 0, 16);
            long offset = 16 + 16L * frames.Count;
            for (int i = 0; i < frames.Count; i++)
            {
                byte[] entry = new byte[16];
                BitConverter.GetBytes(hashes[i]).CopyTo(entry, 0);
                BitConverter.GetBytes((uint)offset).CopyTo(entry, 8);
                BitConverter.GetBytes((uint)frames[i].Count).CopyTo(entry, 12);
                file.Write(entry, 0, 16);
                offset += frames[i].Count * 2;
            }
            foreach (List<ushort> words in frames)
            {
                byte[] data = new byte[words.Count * 2];
                for (int i = 0; i < words.Count; i++) BitConverter.GetBytes(words[i]).CopyTo(data, 2 * i);
                file.Write(data, 0, data.Length);
            }
        }
        return frames.Count;
    }
}
'@

Say (L "Spielordner: $Install" "Game folder: $Install")
Say (L "Sprache: $gameLanguage, Ziel: $target" "Language: $gameLanguage, target: $target")

# --- upscale (the work folder must hold only the pictures of this step) -------
# Real-ESRGAN over a folder, in batches of at most 2000 pictures, each in a
# process of its own: one process over many thousand pictures starts to give
# noise after a while (seen with 60000 sprite pictures on an RTX 5090)
$EsrganBatch = 2000
function Invoke-Esrgan([string]$from, [string]$to, [string]$format, [string]$part, [string]$model = $Model, [int]$factor = $Scale, [int]$batchSize = $EsrganBatch) {
    $files = @(Get-ChildItem -Path $from -File)
    $count = $files.Count
    $batches = @($from)
    if ($count -gt $batchSize) {
        $batches = @()
        for ($i = 0; $i -lt $count; $i += $batchSize) {
            $dir = Join-Path $from ('_teil' + ($i / $batchSize))
            New-Item -ItemType Directory -Force $dir | Out-Null
            $files[$i..([math]::Min($i + $batchSize, $count) - 1)] | Move-Item -Destination $dir
            $batches += $dir
        }
    }
    # Real-ESRGAN sometimes hangs at the end of a batch (seen with one picture
    # left of 2000): without a new result for some minutes it is stopped, and
    # only the pictures without a result go again, on the graphics card once
    # more, then on a second one if there is one (Real-ESRGAN has no
    # processor mode: -g -1 is "invalid gpu device")
    $attempts = @(@{ Extra = @(); Minutes = 3 }, @{ Extra = @(); Minutes = 3 }, @{ Extra = @('-g', '1'); Minutes = 3 })
    foreach ($batch in $batches) {
        $ok = $false
        $rest = Join-Path $batch '_rest'
        for ($a = 0; $a -le $attempts.Count; $a++) {
            $missing = @(Get-ChildItem -Path $batch -File | Where-Object { -not (Test-Path (Join-Path $to "$($_.BaseName).$format")) })
            if ($missing.Count -eq 0) { $ok = $true; break }
            if ($a -eq $attempts.Count) { break }
            $source = $batch
            if ($a -gt 0) {
                if ($attempts[$a].Extra.Count) { Say (L 'Mit der Grafikkarte ging es nicht, versuche es mit einer zweiten ...' "The graphics card did not work, trying a second one ...") }
                else { Say (L "Real-ESRGAN kam nicht weiter, rechne die fehlenden Bilder ($($missing.Count)) noch einmal ..." "Real-ESRGAN got stuck, upscaling the missing pictures ($($missing.Count)) again ...") }
                Remove-Item -Recurse -Force $rest -ErrorAction SilentlyContinue
                New-Item -ItemType Directory -Force $rest | Out-Null
                $missing | Copy-Item -Destination $rest
                $source = $rest
            }
            # its progress goes to stderr; a log keeps PowerShell from taking it as an error
            $quoted = @('-i', "`"$source`"", '-o', "`"$to`"", '-n', $model, '-s', "$factor", '-f', $format)
            $process = Start-Process -FilePath $esrgan.FullName -ArgumentList ($quoted + $attempts[$a].Extra) -NoNewWindow -PassThru `
                -RedirectStandardError (Join-Path $work 'esrgan.log') -RedirectStandardOutput (Join-Path $work 'esrgan-out.log')
            $last = -1
            $since = Get-Date
            while (-not $process.WaitForExit(1000)) {
                $done = @(Get-ChildItem -Path $to -File).Count
                Progress $part $done $count
                if ($done -ne $last) { $last = $done; $since = Get-Date }
                elseif (((Get-Date) - $since).TotalMinutes -ge $attempts[$a].Minutes) {
                    & taskkill.exe /T /F /PID $process.Id 2>&1 | Out-Null
                    $process.WaitForExit(10000) | Out-Null
                    break
                }
            }
            Progress $part (@(Get-ChildItem -Path $to -File).Count) $count
            Write-Gpus
        }
        Remove-Item -Recurse -Force $rest -ErrorAction SilentlyContinue
        if (-not $ok) { return $false }
    }
    Add-TestNoise $to $format
    return $true
}

# the graphics cards Real-ESRGAN sees (first lines of its log), once, so a
# report shows on which card the pictures were made
$script:gpusWritten = $false
function Write-Gpus {
    if ($script:gpusWritten) { return }
    $script:gpusWritten = $true
    $log = Join-Path $work 'esrgan.log'
    if (-not (Test-Path $log)) { return }
    $gpus = @(Select-String -Path $log -Pattern '^\[(\d+) (.+?)\]\s+queueC' | ForEach-Object { "[$($_.Matches[0].Groups[1].Value)] $($_.Matches[0].Groups[2].Value)" } | Select-Object -Unique)
    if ($gpus.Count) { Say ((L 'Grafikkarten (Vulkan): ' 'Graphics cards (Vulkan): ') + ($gpus -join ', ')) }
}

# for tests (-TestNoise <regex>): the results whose name matches turn into
# noise, as Real-ESRGAN gives them on some graphics cards
function Add-TestNoise([string]$dir, [string]$format) {
    if (-not $TestNoise) { return }
    # (video frames get it where they are checked, see Test-VideoFrames: the
    # ffmpeg of the game writes no WebP)
    if ($format -ne 'png') { return }
    foreach ($f in Get-ChildItem -Path $dir -File -Filter "*.$format" | Where-Object { $_.BaseName -match $TestNoise -and -not $_.BaseName.EndsWith([Ctp2Assets]::MaskSuffix) }) {
        [Ctp2Assets]::NoisePng($f.FullName, $f.FullName)
    }
}

# the second try takes the other model: realesrgan-x4plus gives noise for
# some pictures every time (40 dark unit frames at 2x on an RTX 5090, with
# any tile size and with TTA), realesr-animevideov3 made all of them
function Get-OtherModel([string]$model) {
    if ($model -like 'realesrgan-x4*') { return @{ Model = 'realesr-animevideov3'; Factor = $Scale } }
    return @{ Model = 'realesrgan-x4plus'; Factor = 4 }
}

# what stays original because Real-ESRGAN gave noise the second time too;
# summed up at the end, and for the setup window
$script:originals = [ordered]@{}
function Write-Original([string]$part, [int]$count, [string]$text) {
    if ($count -le 0) { return }
    $script:originals[$part] = $text
    Write-Host "##ORIGINAL $part $count"
}

# --- collect the images (later sources override earlier ones, like the game) --
$ok = 0
if (-not $NoImages) {
    $rims  = @{}
    $loose = @{}
    foreach ($dir in @('default', $gameLanguage)) {
        foreach ($kind in @(@{ folder = 'pictures'; zfs = 'pic565.zfs' }, @{ folder = 'patterns'; zfs = 'pat565.zfs' })) {
            $base = Join-Path $data "$dir\graphics\$($kind.folder)"
            $zfs = Join-Path $base $kind.zfs
            if (Test-Path $zfs) {
                $entries = [Ctp2Assets]::ReadZfs($zfs)
                foreach ($name in $entries.Keys) {
                    if ($name -like '*.rim') { $rims[[IO.Path]::GetFileNameWithoutExtension($name).ToLower()] = $entries[$name] }
                }
            }
            if (Test-Path $base) {
                foreach ($f in Get-ChildItem -Path $base -Filter '*.tga') {
                    $loose[$f.BaseName.ToLower()] = $f.FullName
                }
            }
        }
    }
    # a loose .tga overrides the picture of the package; where both exist the
    # package version is kept as <name>_rim (the classic interface asks for
    # name.rim to get the original picture, see LoadHD in the game)
    $sources = [ordered]@{}
    foreach ($name in $rims.Keys) {
        $key = $name
        if ($loose.ContainsKey($name)) { $key = $name + '_rim' }
        $sources[$key] = @{ rim = $rims[$name] }
    }
    foreach ($name in $loose.Keys) { $sources[$name] = @{ tga = $loose[$name] } }
    # the mouse cursors (black is their transparent color)
    foreach ($dir in @('default', $gameLanguage)) {
        $base = Join-Path $data "$dir\graphics\cursors"
        if (Test-Path $base) {
            foreach ($f in Get-ChildItem -Path $base -Filter '*.tga') { $sources[$f.BaseName.ToLower()] = @{ tga = $f.FullName; black = $true } }
        }
    }
    Say (L "Bilder gefunden: $($sources.Count)" "Images found: $($sources.Count)")
    if ($Status) {
        $done = @($sources.Keys | Where-Object { -not $redoImages -and ($skipped[$_] -or (Test-Path (Join-Path $target "$_.tga"))) }).Count
        Write-Host "##STATUS bilder $done $($sources.Count)"
        $sources = [ordered]@{}
    }

    # --- export (only what is not done yet) -----------------------------------------
    $todo = @()
    $n = 0
    foreach ($name in $sources.Keys) {
        if (($n++ % 100) -eq 0) { Progress 'vorbereiten' $n $sources.Count }
        if (-not $redoImages -and ($skipped[$name] -or (Test-Path (Join-Path $target "$name.tga")))) { continue }
        $src = $sources[$name]
        $w = 0; $h = 0
        try {
            if ($src.rim) { $rgb = [Ctp2Assets]::DecodeRim($src.rim, [ref]$w, [ref]$h) }
            else          { $rgb = [Ctp2Assets]::DecodeTga([IO.File]::ReadAllBytes($src.tga), [ref]$w, [ref]$h) }
            if ($w -lt 1 -or $h -lt 1) { continue }
            [Ctp2Assets]::BlackKey = [bool]$src.black
            [Ctp2Assets]::Export($rgb, $w, $h, $name, $inDir, $origDir)
            $todo += $name
        } catch {
            Say (L "  uebersprungen: $name ($($_.Exception.Message))" "  skipped: $name ($($_.Exception.Message))")
            if (-not $skipped[$name]) { Add-Content -Path $skippedList -Value $name; $skipped[$name] = $true }
        }
    }
    if ($todo.Count -eq 0) {
        Say (L 'Bilder: alles schon hochskaliert. (Mit -Force neu erzeugen.)' "Images: all upscaled already. (-Force makes them again.)")
    } else {
        Say (L "Hochzuskalieren: $($todo.Count) Bilder" "To upscale: $($todo.Count) images")
        Say (L "Skaliere mit Real-ESRGAN ($Model, $Scale-fach) ... das kann je nach Grafikkarte einige Minuten dauern." "Upscaling with Real-ESRGAN ($Model, $($Scale)x) ... depending on the graphics card this takes some minutes.")
        # smaller batches than for the sprites: the noise of Real-ESRGAN came
        # here already within one batch of 2000 on a player's graphics card
        Invoke-Esrgan $inDir $outDir 'png' 'bilder' -batchSize 500 | Out-Null

        # --- import (a picture that came out as noise is not taken) ---------------
        function Import-Images([string[]]$names, [string]$from, [bool]$report) {
            $noisy = @()
            $n = 0
            foreach ($name in $names) {
                if ($report -and ($n++ % 100) -eq 0) { Progress 'einlesen' $n $names.Count }
                $up = Join-Path $from "$name.png"
                if (-not (Test-Path $up)) { Say (L "  fehlt: $name" "  missing: $name"); continue }
                try {
                    [Ctp2Assets]::BlackKey = [bool]$sources[$name].black
                    if ([Ctp2Assets]::Import($up, (Join-Path $origDir "$name.png"), $Scale, (Join-Path $target "$name.tga"))) { $script:ok++ }
                    else { $noisy += $name }
                } catch {
                    Say (L "  fehlgeschlagen: $name ($($_.Exception.Message))" "  failed: $name ($($_.Exception.Message))")
                }
            }
            return , $noisy
        }
        $noisy = Import-Images $todo $outDir $true
        if ($noisy.Count -gt 0) {
            # once more on their own, in small batches
            Say (L "Bilder: $($noisy.Count) fehlerhaft (Rauschen), rechne sie neu ..." "Images: $($noisy.Count) faulty (noise), upscaling them again ...")
            $retryIn  = Join-Path $work 'bilder_nochmal_ein'
            $retryOut = Join-Path $work 'bilder_nochmal_aus'
            foreach ($d in @($retryIn, $retryOut)) {
                Remove-Item -Recurse -Force $d -ErrorAction SilentlyContinue
                New-Item -ItemType Directory -Force $d | Out-Null
            }
            foreach ($name in $noisy) {
                foreach ($file in @("$name.png", "$name$([Ctp2Assets]::MaskSuffix).png")) {
                    Get-ChildItem -Path $inDir -Recurse -File -Filter $file | Select-Object -First 1 | Copy-Item -Destination $retryIn
                }
            }
            $other = Get-OtherModel $Model
            if (Invoke-Esrgan $retryIn $retryOut 'png' 'bilder' $other.Model $other.Factor -batchSize 100) {
                if ($other.Factor -ne $Scale) { [Ctp2Tiles]::Resize($retryOut, $Scale, $other.Factor) }
            }
            $still = Import-Images $noisy $retryOut $false
            # still noise: no HD version, the game shows the original picture;
            # an HD file from an earlier run goes too (it may be the noise of
            # that run)
            foreach ($name in $still) {
                Remove-Item (Join-Path $target "$name.tga") -ErrorAction SilentlyContinue
                Say (L "  bleibt Original: $name" "  stays original: $name")
            }
            Write-Original 'bilder' $still.Count (L "Oberflaeche: $($still.Count) Bilder" "Interface: $($still.Count) images")
        }
        Say (L "Bilder: $ok von $($todo.Count) fertig." "Images: $ok of $($todo.Count) done.")
        if ($ok -eq $todo.Count) { MarkLanguage 'bilder' }
    }
}

# --- the terrain of the map (base tiles, transitions, hats, rivers, roads) ------
# goes to one file in the format of the game, which reads it when the map
# is drawn in the pixels of the frame (TileSet::ScaleUp)
$tileSource  = Join-Path $data 'default\graphics\tiles\gtset565.til'
$terrainFile = Join-Path $target 'tiles\gtset565.hd'
# the parts that stayed original (noise); while it is there the step is open
$terrainMarker = Join-Path $target 'tiles\_original.txt'
$terrainDone = (Test-Path $terrainFile) -and -not (Test-Path $terrainMarker) -and -not $Force
if ($Status) {
    $done = if ($terrainDone) { 1 } else { 0 }
    Write-Host "##STATUS gelaende $done 1"
} elseif (-not $NoTerrain) {
    if (-not (Test-Path $tileSource)) {
        Say (L 'Gelaende: gtset565.til nicht gefunden.' 'Terrain: gtset565.til not found.')
    } elseif ($terrainDone) {
        Say (L 'Gelaende: schon hochskaliert.' 'Terrain: upscaled already.')
    } else {
        $tilesIn  = Join-Path $work 'gelaende_ein'
        $tilesOut = Join-Path $work 'gelaende_aus'
        foreach ($d in @($tilesIn, $tilesOut, (Split-Path $terrainFile))) { New-Item -ItemType Directory -Force $d | Out-Null }
        $count = [Ctp2Tiles]::Load($tileSource)
        Say (L "Gelaende: $count Teile (Kacheln, Uebergaenge, Berge und Waelder, Fluesse, Ausbauten)" "Terrain: $count parts (tiles, transitions, hills and forests, rivers, improvements)")
        [Ctp2Tiles]::Export($tilesIn)
        # models of the realesrgan-x4 family only make 4x; their results are
        # made smaller to the scale
        $terrainFactor = if ($TerrainModel -like 'realesrgan-x4*') { 4 } else { $Scale }
        if (Invoke-Esrgan $tilesIn $tilesOut 'png' 'gelaende' $TerrainModel $terrainFactor) {
            if ($terrainFactor -ne $Scale) { [Ctp2Tiles]::Resize($tilesOut, $Scale, $terrainFactor) }
            [Ctp2Tiles]::Collect($tilesOut, $Scale) | Out-Null
            # parts with noise once more on their own, else they stay original
            $failed = @([Ctp2Tiles]::Failed)
            if ($failed.Count -gt 0) {
                Say (L "Gelaende: $($failed.Count) Teile fehlerhaft (Rauschen), rechne sie neu ..." "Terrain: $($failed.Count) parts faulty (noise), upscaling them again ...")
                $retryIn  = Join-Path $work 'gelaende_nochmal_ein'
                $retryOut = Join-Path $work 'gelaende_nochmal_aus'
                foreach ($d in @($retryIn, $retryOut)) { New-Item -ItemType Directory -Force $d | Out-Null }
                foreach ($name in $failed) {
                    foreach ($file in @("$name.png", "$name$([Ctp2Assets]::MaskSuffix).png")) {
                        Get-ChildItem -Path $tilesIn -Recurse -File -Filter $file | Select-Object -First 1 | Copy-Item -Destination $retryIn
                    }
                }
                $other = Get-OtherModel $TerrainModel
                if (Invoke-Esrgan $retryIn $retryOut 'png' 'gelaende' $other.Model $other.Factor -batchSize 100) {
                    if ($other.Factor -ne $Scale) { [Ctp2Tiles]::Resize($retryOut, $Scale, $other.Factor) }
                    [Ctp2Tiles]::Collect($retryOut, $Scale) | Out-Null
                    $failed = @([Ctp2Tiles]::Failed)
                }
            }
            $made = [Ctp2Tiles]::Write($Scale, $terrainFile)
            if ($failed.Count -gt 0) {
                Set-Content -Path $terrainMarker -Value $failed
                Write-Original 'gelaende' $failed.Count (L "Gelaende: $($failed.Count) Teile" "Terrain: $($failed.Count) parts")
            } else {
                Remove-Item $terrainMarker -ErrorAction SilentlyContinue
            }
            Say (L "Gelaende: $made Teile fertig." "Terrain: $made parts done.")
        } else {
            Say (L 'Gelaende: Hochskalieren fehlgeschlagen.' 'Terrain: upscaling failed.')
        }
    }
}

# --- the sprites of the map (units, cities, goods, effects) ---------------------
# the game exports every frame (ctp2 spriteexport:<folder>, no window); they
# go to one file with an index by the hash of each frame (spriteutils_HDFrame)
$spriteFile = Join-Path $target 'sprites\sprites.hd'
$gameExe = $null
foreach ($sub in @('x64\', '')) {
    if ($program -and (Test-Path (Join-Path $program ($sub + 'ctp2.exe')))) { $gameExe = Join-Path $program ($sub + 'ctp2.exe'); break }
}
# the frames that stayed original (noise); a new run makes only these
$spriteMarker = Join-Path $target 'sprites\_original.txt'
$spritesDone = (Test-Path $spriteFile) -and -not (Test-Path $spriteMarker) -and -not $Force
if ($Status) {
    $done = if ($spritesDone) { 1 } else { 0 }
    Write-Host "##STATUS sprites $done 1"
} elseif (-not $NoSprites) {
    if ($spritesDone) {
        Say (L 'Einheiten und Staedte: schon hochskaliert.' 'Units and cities: upscaled already.')
    } elseif (-not $gameExe) {
        Say (L 'Einheiten und Staedte: ctp2.exe nicht gefunden.' 'Units and cities: ctp2.exe not found.')
    } else {
        $spriteTga = Join-Path $work 'sprites_tga'
        $spriteIn  = Join-Path $work 'sprites_ein'
        $spriteOut = Join-Path $work 'sprites_aus'
        foreach ($d in @($spriteTga, $spriteIn, $spriteOut, (Split-Path $spriteFile))) { New-Item -ItemType Directory -Force $d | Out-Null }
        $only = $null
        if ((Test-Path $spriteFile) -and (Test-Path $spriteMarker) -and -not $Force) {
            $only = @(Get-Content $spriteMarker | Where-Object { $_.Trim() })
            $kept = [Ctp2Sprites]::Load($spriteFile)
            Say (L "Einheiten und Staedte: $kept Einzelbilder sind fertig, rechne die $($only.Count) im Original gebliebenen neu ..." "Units and cities: $kept frames are done, upscaling the $($only.Count) that stayed original again ...")
        }
        Say (L 'Einheiten und Staedte: das Spiel gibt die Bilder aus ...' 'Units and cities: the game writes out the frames ...')
        $process = Start-Process -FilePath $gameExe -ArgumentList "spriteexport:$spriteTga" -WorkingDirectory (Split-Path $gameExe) -Wait -PassThru
        if (-not (Test-Path (Join-Path $spriteTga '_export.txt'))) {
            Say (L 'Einheiten und Staedte: die Ausgabe des Spiels ist fehlgeschlagen.' 'Units and cities: the export of the game failed.')
        } else {
            $count = [Ctp2Sprites]::Export($spriteTga, $spriteIn, $only)
            Say (L "Einheiten und Staedte: $count Einzelbilder" "Units and cities: $count frames")
            $spriteFactor = if ($SpriteModel -like 'realesrgan-x4*') { 4 } else { $Scale }
            if (Invoke-Esrgan $spriteIn $spriteOut 'png' 'sprites' $SpriteModel $spriteFactor) {
                if ($spriteFactor -ne $Scale) { [Ctp2Tiles]::Resize($spriteOut, $Scale, $spriteFactor) }
                [Ctp2Sprites]::Collect($spriteTga, $spriteOut, $Scale) | Out-Null
                # pictures with noise once more on their own (else they stay enlarged)
                $failed = @([Ctp2Sprites]::Failed)
                if ($failed.Count -gt 0) {
                    Say (L "Einheiten und Staedte: $($failed.Count) Bilder fehlerhaft, rechne sie neu ..." "Units and cities: $($failed.Count) pictures faulty, upscaling them again ...")
                    $retryIn  = Join-Path $work 'sprites_nochmal_ein'
                    $retryOut = Join-Path $work 'sprites_nochmal_aus'
                    foreach ($d in @($retryIn, $retryOut)) { New-Item -ItemType Directory -Force $d | Out-Null }
                    foreach ($name in $failed) {
                        Get-ChildItem -Path $spriteIn -Recurse -File -Filter "$name*.png" | Copy-Item -Destination $retryIn
                    }
                    $other = Get-OtherModel $SpriteModel
                    if (Invoke-Esrgan $retryIn $retryOut 'png' 'sprites' $other.Model $other.Factor -batchSize 100) {
                        if ($other.Factor -ne $Scale) { [Ctp2Tiles]::Resize($retryOut, $Scale, $other.Factor) }
                        [Ctp2Sprites]::Collect($spriteTga, $retryOut, $Scale) | Out-Null
                        $failed = @([Ctp2Sprites]::Failed)
                    }
                }
                $made = [Ctp2Sprites]::Write($Scale, $spriteFile)
                if ($failed.Count -gt 0) {
                    Set-Content -Path $spriteMarker -Value $failed
                    Write-Original 'sprites' $failed.Count (L "Einheiten und Staedte: $($failed.Count) Einzelbilder" "Units and cities: $($failed.Count) frames")
                } else {
                    Remove-Item $spriteMarker -ErrorAction SilentlyContinue
                }
                Say (L "Einheiten und Staedte: $made Einzelbilder in HD fertig; $($failed.Count) bleiben im Original (Rauschen), $([Ctp2Sprites]::TooLarge) sind zu gross fuer das Spiel und bleiben vergroessert." "Units and cities: $made frames done in HD; $($failed.Count) stay original (noise), $([Ctp2Sprites]::TooLarge) are too large for the game and stay enlarged.")
            } else {
                Say (L 'Einheiten und Staedte: Hochskalieren fehlgeschlagen.' 'Units and cities: upscaling failed.')
            }
        }
    }
}

# --- the videos -------------------------------------------------------------------
# ffmpeg.exe is built with the game (FFmpeg, LGPL) and comes with the release
$ffmpeg = $null
foreach ($p in @($PSScriptRoot, $Install, $program, $(if ($program) { Join-Path $program 'x64' }),
                 (Join-Path $Install 'ctp2_code\msvc\bin\x64'))) {
    if ($p -and (Test-Path (Join-Path $p 'ffmpeg.exe'))) { $ffmpeg = Join-Path $p 'ffmpeg.exe'; break }
}

function Invoke-Ffmpeg([string[]]$arguments) {
    $quoted = @('-hide_banner', '-y') + ($arguments | ForEach-Object { if ($_ -match '\s') { "`"$_`"" } else { $_ } })
    $process = Start-Process -FilePath $ffmpeg -ArgumentList $quoted -NoNewWindow -Wait -PassThru `
        -RedirectStandardError (Join-Path $work 'ffmpeg.log') -RedirectStandardOutput (Join-Path $work 'ffmpeg-out.log')
    return $process.ExitCode
}

$videos = [ordered]@{}
foreach ($dir in @('default', $gameLanguage)) {
    $base = Join-Path $data "$dir\videos"
    if (Test-Path $base) {
        foreach ($f in Get-ChildItem -Path $base -Filter '*.avi') { $videos[$f.BaseName.ToLower()] = $f.FullName }
    }
}
$videoDir = Join-Path $target 'videos'
# the videos with frames that stayed original (noise); they count as open
$videoMarker = Join-Path $videoDir '_original.txt'
$videoOriginal = @{}
if (Test-Path $videoMarker) { foreach ($l in Get-Content $videoMarker) { if ($l.Trim()) { $videoOriginal[$l.Trim()] = $true } } }
function Test-VideoDone([string]$name) { return -not $redoVideos -and -not $videoOriginal[$name] -and (Test-Path (Join-Path $videoDir "$name.mkv")) }
$videoTodo = @($videos.Keys | Where-Object { -not $NoVideos } | Where-Object { -not (Test-VideoDone $_) })

# the upscaled frames (upDir\*.webp) made small again by ffmpeg and compared
# with the originals (origDir\*.bmp); returns the names of the noisy ones
function Test-VideoFrames([string]$origDir, [string]$upDir) {
    $small = Join-Path $work 'video_klein'
    Remove-Item -Recurse -Force $small -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $small | Out-Null
    Invoke-Ffmpeg @('-i', (Join-Path $upDir '%05d.webp'), '-vf', "scale=iw/$($Scale):ih/$($Scale):flags=area", (Join-Path $small '%05d.bmp')) | Out-Null
    if ($TestNoise) {
        foreach ($f in Get-ChildItem -Path $small -Filter '*.bmp' | Where-Object { $_.BaseName -match $TestNoise }) { [Ctp2Assets]::NoisePng($f.FullName, $f.FullName) }
    }
    return [Ctp2Assets]::NoisyFrames($origDir, $small)
}

if ($Status) {
    $done = @($videos.Keys | Where-Object { Test-VideoDone $_ }).Count
    Write-Host "##STATUS videos $done $($videos.Count)"
    Remove-Item -Recurse -Force $work
    exit 0
}
$videoOk = 0
if ($NoVideos) {
    # not wanted
} elseif (-not $ffmpeg) {
    Say (L 'Videos: ffmpeg.exe nicht gefunden (gehoert neben dieses Skript), Videos bleiben im Original.' "Videos: ffmpeg.exe not found (belongs next to this script), the videos stay original.")
} elseif ($videoTodo.Count -eq 0) {
    Say (L 'Videos: alles schon hochskaliert.' "Videos: all upscaled already.")
} else {
    New-Item -ItemType Directory -Force $videoDir | Out-Null
    Say (L "Videos: $($videoTodo.Count) hochzuskalieren, je etwa eine halbe Minute ..." "Videos: $($videoTodo.Count) to upscale ...")
    $frames    = Join-Path $work 'video_ein'
    $framesPng = Join-Path $work 'video_ein_png'
    $upFrames  = Join-Path $work 'video_aus'
    $bitrate  = "$([int]($Scale * $Scale * 500))k"
    $n = 0
    foreach ($name in $videoTodo) {
        $n++
        Say "  ($n/$($videoTodo.Count)) $name"
        Progress 'videos' ($n - 1) $videoTodo.Count
        $source = $videos[$name]
        foreach ($d in @($frames, $framesPng, $upFrames)) {
            Remove-Item -Recurse -Force $d -ErrorAction SilentlyContinue
            New-Item -ItemType Directory -Force $d | Out-Null
        }
        # the frame rate of the original (all of them have 15)
        Invoke-Ffmpeg @('-i', $source) | Out-Null
        $rate = '15'
        $match = Select-String -Path (Join-Path $work 'ffmpeg.log') -Pattern '([\d.]+) fps' | Select-Object -First 1
        if ($match) { $rate = $match.Matches[0].Groups[1].Value }

        # the ffmpeg of the game writes no PNG either (no zlib): the frames
        # come out as BMP and go to PNG for Real-ESRGAN via .NET instead
        if ((Invoke-Ffmpeg @('-i', $source, '-fps_mode', 'passthrough', (Join-Path $frames '%05d.bmp'))) -ne 0) {
            Say (L "    uebersprungen: Video nicht lesbar" "    skipped: video not readable"); continue
        }
        foreach ($bmp in Get-ChildItem -Path $frames -Filter '*.bmp') {
            $bitmap = New-Object System.Drawing.Bitmap($bmp.FullName)
            $bitmap.Save((Join-Path $framesPng ($bmp.BaseName + '.png')), [System.Drawing.Imaging.ImageFormat]::Png)
            $bitmap.Dispose()
        }
        if (-not (Invoke-Esrgan $framesPng $upFrames 'webp' 'videobilder')) { Say (L "    uebersprungen: Hochskalieren fehlgeschlagen" "    skipped: upscaling failed"); continue }

        # frames with noise once more on their own; still noise: the original
        # frame, enlarged smoothly, so the video keeps running
        $sequence = Join-Path $upFrames '%05d.webp'
        $noisy = @(Test-VideoFrames $framesPng $upFrames)
        if ($noisy.Count -gt 0) {
            Say (L "    $($noisy.Count) Bilder fehlerhaft (Rauschen), rechne sie neu ..." "    $($noisy.Count) frames faulty (noise), upscaling them again ...")
            $retryIn  = Join-Path $work 'video_nochmal_ein'
            $retryOut = Join-Path $work 'video_nochmal_aus'
            foreach ($d in @($retryIn, $retryOut)) {
                Remove-Item -Recurse -Force $d -ErrorAction SilentlyContinue
                New-Item -ItemType Directory -Force $d | Out-Null
            }
            foreach ($frame in $noisy) { Copy-Item (Join-Path $framesPng "$frame.png") $retryIn }
            if (Invoke-Esrgan $retryIn $retryOut 'webp' 'videobilder' -batchSize 100) {
                Copy-Item (Join-Path $retryOut '*.webp') $upFrames -Force
                $noisy = @(Test-VideoFrames $framesPng $upFrames)
            }
            if ($noisy.Count -gt 0) {
                # the ffmpeg of the game writes no WebP: the frames of this video
                # go as BMP (only here, they take much room)
                $bmpFrames = Join-Path $work 'video_bmp'
                Remove-Item -Recurse -Force $bmpFrames -ErrorAction SilentlyContinue
                New-Item -ItemType Directory -Force $bmpFrames | Out-Null
                Invoke-Ffmpeg @('-i', $sequence, (Join-Path $bmpFrames '%05d.bmp')) | Out-Null
                foreach ($frame in $noisy) {
                    Invoke-Ffmpeg @('-i', (Join-Path $frames "$frame.bmp"), '-vf', "scale=iw*$($Scale):ih*$($Scale):flags=lanczos", (Join-Path $bmpFrames "$frame.bmp")) | Out-Null
                }
                $sequence = Join-Path $bmpFrames '%05d.bmp'
                Say (L "    $($noisy.Count) Bilder bleiben im Original" "    $($noisy.Count) frames stay original")
            }
        }
        if ($noisy.Count -gt 0) { $videoOriginal[$name] = $true } else { $videoOriginal.Remove($name) }

        # H.264 by Windows (Media Foundation), MPEG-4 where that is missing; the sound stays
        # written under a temporary name, so a cancelled run leaves no half video
        $out = Join-Path $videoDir "$name.tmp.mkv"
        $encodeFrom = @('-framerate', $rate, '-i', $sequence, '-i', $source, '-map', '0:v', '-map', '1:a?', '-c:a', 'copy')
        $code = Invoke-Ffmpeg ($encodeFrom + @('-c:v', 'h264_mf', '-b:v', $bitrate, '-pix_fmt', 'nv12', $out))
        if ($code -ne 0) { $code = Invoke-Ffmpeg ($encodeFrom + @('-c:v', 'mpeg4', '-q:v', '2', $out)) }
        if ($code -eq 0) { Move-Item -Force $out (Join-Path $videoDir "$name.mkv"); $videoOk++ } else { Remove-Item $out -ErrorAction SilentlyContinue; Say (L "    fehlgeschlagen (siehe ffmpeg)" "    failed (see ffmpeg)") }
    }
    Progress 'videos' $videoTodo.Count $videoTodo.Count
    Say (L "Videos: $videoOk von $($videoTodo.Count) fertig." "Videos: $videoOk of $($videoTodo.Count) done.")
    if ($videoOk -eq $videoTodo.Count) { MarkLanguage 'videos' }
    $marked = @($videoOriginal.Keys | Sort-Object)
    if ($marked.Count -gt 0) {
        Set-Content -Path $videoMarker -Value $marked
        Write-Original 'videos' $marked.Count (L "Videos: $($marked -join ', ') (einzelne Bilder)" "Videos: $($marked -join ', ') (single frames)")
    } else {
        Remove-Item $videoMarker -ErrorAction SilentlyContinue
    }
}
Remove-Item -Recurse -Force $work

if ($script:originals.Count -gt 0) {
    Say ''
    Say (L 'Nicht alles liess sich sauber hochrechnen (Real-ESRGAN lieferte auch beim zweiten Mal Rauschen). Diese Teile zeigt das Spiel im Original:' 'Not everything could be upscaled cleanly (Real-ESRGAN gave noise the second time too). The game shows these parts in the original:')
    foreach ($text in $script:originals.Values) { Say "  - $text" }
    Say (L 'Starte den Schritt einfach noch einmal (ohne "neu erzeugen"): Dann werden diese Teile neu gerechnet. Das laesst sich wiederholen, bis alles klappt.' 'Just run the step again (without "create again"): these parts are made again. You can repeat that until everything works.')
}

Say ''
Say (L "Fertig. HD-Dateien in $target." "Done. HD files in $target.")
Say (L 'Die HD-Dateien gelten fuer die eingestellte Skalierung. Rueckgaengig: den Ordner redux_hires loeschen.' "The HD files are for the chosen scaling. To undo: delete the folder redux_hires.")
