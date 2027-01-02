// Command-line arguments are already separated by the operating system.
// Never scan inside file names for game switches.
#ifndef CTP2_LAUNCH_OPTIONS_H
#define CTP2_LAUNCH_OPTIONS_H

#include <algorithm>
#include <string>
#include <vector>

struct LaunchOptions
{
	std::string save, scenario, spriteExport;
	int networkPort = 0;
	std::vector<std::string> flags;

	bool Has(const std::string &name) const
	{
		return std::find(flags.begin(), flags.end(), name) != flags.end();
	}

	bool Parse(const std::vector<std::string> &args)
	{
		for (size_t i = 0; i < args.size(); ++i)
		{
			const std::string &arg = args[i];
			if (arg == "-netport" || arg.compare(0, 9, "-netport=") == 0)
			{
				if (arg == "-netport" && i + 1 == args.size()) return false;
				const std::string value = arg == "-netport" ? args[++i] : arg.substr(9);
				networkPort = 0;
				for (char digit : value)
				{
					if (digit < '0' || digit > '9') return false;
					networkPort = networkPort * 10 + digit - '0';
					if (networkPort > 65535) return false;
				}
				if (!networkPort) return false;
			}
			else if (arg.compare(0, 13, "spriteexport:") == 0 || arg.compare(0, 14, "-spriteexport:") == 0)
			{
				spriteExport = arg.substr(arg.find(':') + 1);
				if (spriteExport.empty()) return false;
			}
			else if (arg.compare(0, 2, "-l") == 0 || arg.compare(0, 2, "-s") == 0)
			{
				std::string &value = arg[1] == 'l' ? save : scenario;
				if (!value.empty()) return false;
				value = arg.substr(2);
				if (value.empty() && i + 1 < args.size()) value = args[++i];
				if (value.empty()) return false;
			}
			else
			{
				const size_t first = arg.find_first_not_of('-');
				if (first != std::string::npos) flags.push_back(arg.substr(first));
			}
		}
		return true;
	}
};

#endif
