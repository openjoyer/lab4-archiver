#include "../include/archive/archive_manager.hpp"
#include "../include/parser/argparser.hpp"
#include <iostream>
#include <string>
#include <vector>

struct Flags {
	bool create;
	bool list;
	bool extract;
	bool append;
	bool to_delete;
	bool concatenate;
};

static void ConfigureParser(nargparse::ArgumentParser& parser, Flags& flags, std::string& archive_name, std::string& file_path) {
	nargparse::AddFlag(parser, "-c", "--create", &flags.create);
	nargparse::AddFlag(parser, "-l", "--list", &flags.list);
	nargparse::AddFlag(parser, "-x", "--extract", &flags.extract);
	nargparse::AddFlag(parser, "-a", "--append", &flags.append);
	nargparse::AddFlag(parser, "-d", "--delete", &flags.to_delete);
	nargparse::AddFlag(parser, "-A", "--concatenate", &flags.concatenate);
	nargparse::AddArgument(parser, "-f", "--file", &archive_name, "File");
	nargparse::AddArgument(parser, &file_path, "Files");
}

static void ProcessFlags(Flags& flags, std::string& archive_name, std::vector<std::string>& files) {
	ArchiveManager manager;
	if(flags.create) {
		manager.CreateArchive(archive_name, files);
	}
	if(flags.list) {
		std::vector<std::string> list = manager.GetFilesList(archive_name);
		for(int i = 0; i < list.size(); ++i) {
			std::cout << i << ") " << list[i] << std::endl;
		}
	}
	if(flags.extract) {
		manager.ExtractFile(archive_name, files);
	}
	if(flags.append) {
		manager.AppendFile(archive_name, files);
	}
	if(flags.to_delete) {
		manager.DeleteFile(archive_name, files[0]);
	}
	if(flags.concatenate) {
		manager.ConcatenateArchives(files[0], files[1], archive_name);
	}	
}

int main(int argc, char* argv[]) {
	Flags flags {};
	std::string archive_name;
	std::string file_path;
	nargparse::ArgumentParser parser = nargparse::CreateParser();
	
	ConfigureParser(parser, flags, archive_name, file_path);

	if(!nargparse::Parse(parser, argc, argv)) {
		nargparse::FreeParser(parser);
		return 1;
	}

	std::vector<std::string> files = nargparse::GetRepeated(parser, "Files");
	ProcessFlags(flags, archive_name, files);

	nargparse::FreeParser(parser);
	return 0;
}