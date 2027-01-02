ctp2-redux – Call to Power II for today's PCs
=============================================
(Deutsch weiter unten)

What is it?
  A continuation of the Apolyton Edition of Call to Power II: 64-bit,
  sharp magnification for big screens, multiplayer over a direct connection
  (IPv6 too) and HD graphics and videos that the HD setup makes on your
  own PC from your own copy of the game.
  Project page: https://github.com/Rin0h/ctp2-redux

What you need
  Your own copy of Call to Power II (GOG or CD). This package contains no
  original graphics, videos or music.

Installation
  1. Best back up the game folder first (e.g. a copy of
     "C:\GOG Games\Call To Power 2"). The package replaces some files in
     ctp2_data with those of the Apolyton Edition.
  2. Unpack this package into the game folder (where ctp2_data and
     ctp2_program are) and let it replace files.
  3. Play: start ctp2_program\ctp\x64\ctp2.exe (best make a shortcut to
     it; the GOG shortcut and GOG Galaxy still start the original game).
     Window instead of full screen: put the line WindowedMode=Yes into
     ctp2_program\ctp\userprofile-utf8.txt.

HD graphics and videos (optional)
  Start ctp2-redux-hd-setup.bat in the game folder. The setup asks for the
  language (English or German), shows the recommended factor and does four
  steps (interface, videos, terrain, units/cities), each of which can be
  done on its own, cancelled and continued later. The first time it
  downloads Real-ESRGAN from its GitHub page. The results only go to
  ctp2_data\redux_hires; deleting that folder undoes everything. Real-ESRGAN
  needs a graphics card with Vulkan (graphics built into the processor
  work too, only slower).
  Every upscaled picture is checked against its original; where
  Real-ESRGAN gives noise even the second time, the game keeps the
  original. The setup lists such parts at the end: run the step again and
  they are made again.

Licence
  Call to Power II is not free software. Activision released the source
  code in 2003 for personal, non-commercial use only (Licenses\LICENSE.md).
  ctp2-redux is free of charge and non-commercial. The included libraries
  have their own licences (folder Licenses); their source code and that of
  the game are on the project page.


ctp2-redux – Call to Power II für heutige PCs
=============================================

Was ist das?
  Eine Weiterentwicklung der Apolyton Edition von Call to Power II:
  64 Bit, scharfe Vergrößerung für große Bildschirme, Multiplayer über
  Direktverbindung (auch IPv6) und HD-Grafik und -Videos, die der
  HD-Assistent auf deinem eigenen PC aus deinem eigenen Spiel erzeugt.
  Projektseite: https://github.com/Rin0h/ctp2-redux

Was du brauchst
  Deine eigene Kopie von Call to Power II (GOG oder CD). Dieses Paket
  enthält keine Originalgrafiken, -videos oder -musik.

Installation
  1. Am besten vorher den Spielordner sichern (z.B. eine Kopie von
     "C:\GOG Games\Call To Power 2"). Das Paket ersetzt einige Dateien in
     ctp2_data durch die der Apolyton Edition.
  2. Den Inhalt dieses Pakets in den Spielordner entpacken (dorthin, wo
     ctp2_data und ctp2_program liegen) und Dateien ersetzen lassen.
  3. Spielen: ctp2_program\ctp\x64\ctp2.exe starten (am besten eine
     Verknüpfung dazu anlegen; die GOG-Verknüpfung und GOG Galaxy starten
     weiterhin das Originalspiel).
     Fenster statt Vollbild: in ctp2_program\ctp\userprofile-utf8.txt die Zeile
     WindowedMode=Yes eintragen.

HD-Grafik und -Videos (freiwillig)
  ctp2-redux-hd-setup.bat im Spielordner starten. Der Assistent fragt nach
  der Sprache (Deutsch oder Englisch), zeigt den empfohlenen Faktor und
  erledigt vier Schritte (Oberfläche, Videos, Gelände, Einheiten/Städte),
  die sich einzeln machen, abbrechen und später fortsetzen lassen. Er lädt
  beim ersten Mal Real-ESRGAN von dessen GitHub-Seite. Die Ergebnisse
  landen nur in ctp2_data\redux_hires; diesen Ordner löschen macht alles
  rückgängig. Real-ESRGAN braucht eine Grafikkarte mit Vulkan (die Grafik
  im Prozessor geht auch, nur langsamer).
  Jedes hochgerechnete Bild wird mit dem Original verglichen; wo
  Real-ESRGAN auch beim zweiten Mal Rauschen liefert, behält das Spiel das
  Original. Das Setup nennt solche Teile am Ende: den Schritt noch einmal
  starten, dann werden sie neu gerechnet.

Lizenz
  Call to Power II ist keine freie Software. Activision hat den Quellcode
  2003 nur für den persönlichen, nicht-kommerziellen Gebrauch freigegeben
  (Licenses\LICENSE.md). ctp2-redux ist kostenlos und nicht kommerziell.
  Die mitgelieferten Bibliotheken haben eigene Lizenzen (Ordner Licenses);
  ihr Quellcode und der des Spiels stehen auf der Projektseite.
