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
	nargparse::AddFlag(parser, "-c", "--create", &flags.create, "Create archive");
	nargparse::AddFlag(parser, "-l", "--list", &flags.list, "list files from archive");
	nargparse::AddFlag(parser, "-x", "--extract", &flags.extract, "Extract files from archive");
	nargparse::AddFlag(parser, "-a", "--append", &flags.append, "Append files to archive");
	nargparse::AddFlag(parser, "-d", "--delete", &flags.to_delete, "Delete file from archive");
	nargparse::AddFlag(parser, "-A", "--concatenate", &flags.concatenate, "Concatenate two archives");
	nargparse::AddArgument(parser, "-f", "--file", &archive_name, "File");
	nargparse::AddArgument(parser, &file_path, "Files", nargparse::kNargsZeroOrMore);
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
	nargparse::ArgumentParser parser = nargparse::CreateParser("hamarc");
	ConfigureParser(parser, flags, archive_name, file_path);

	std::vector<std::string> files;
	if(!nargparse::Parse(parser, argc, argv)) {
		nargparse::FreeParser(parser);
		return 1;
	}
	int files_count = nargparse::GetRepeatedCount(parser, "Files");
	for(int i = 0; i < files_count; ++i) {
		nargparse::GetRepeated(parser, "Files", i, &file_path);
		files.push_back(file_path);
	}
	ProcessFlags(flags, archive_name, files);

	nargparse::FreeParser(parser);
	return 0;
}
// #include "../include/archive/archive_manager.hpp"
// #include "../include/parser/argparser.hpp"
// #include <iostream>
// #include <string>
// #include <vector>

// struct Flags {
// 	bool create;
// 	bool list;
// 	bool extract;
// 	bool append;
// 	bool to_delete;
// 	bool concatenate;
// };

// static void ConfigureParser(nargparse::ArgumentParser& parser, Flags& flags, std::string& archive_name, std::string& file_path) {
// 	nargparse::AddFlag(parser, "-c", "--create", &flags.create, "Create archive");
// 	nargparse::AddFlag(parser, "-l", "--list", &flags.list, "list files from archive");
// 	nargparse::AddFlag(parser, "-x", "--extract", &flags.extract, "Extract files from archive");
// 	nargparse::AddFlag(parser, "-a", "--append", &flags.append, "Append files to archive");
// 	nargparse::AddFlag(parser, "-d", "--delete", &flags.to_delete, "Delete file from archive");
// 	nargparse::AddFlag(parser, "-A", "--concatenate", &flags.concatenate, "Concatenate two archives");
// 	nargparse::AddArgument(parser, "-f", "--file", &archive_name, "File");
// 	nargparse::AddArgument(parser, &file_path, "Files", nargparse::kNargsOneOrMore);
// }

// static void ProcessFlags(Flags& flags, std::string& archive_name, std::vector<std::string>& files) {
// 	ArchiveManager manager;
// 	if(flags.create) {
// 		manager.CreateArchive(archive_name, files);
// 	}
// 	if(flags.list) {
// 		std::vector<std::string> list = manager.GetFilesList(archive_name);
// 		for(int i = 0; i < list.size(); ++i) {
// 			std::cout << i << ") " << list[i] << std::endl;
// 		}
// 	}
// 	if(flags.extract) {
// 		manager.ExtractFile(archive_name, files);
// 	}
// 	if(flags.append) {
// 		manager.AppendFile(archive_name, files);
// 	}
// 	if(flags.to_delete) {
// 		manager.DeleteFile(archive_name, files[0]);
// 	}
// 	if(flags.concatenate) {
// 		manager.ConcatenateArchives(files[0], files[1], archive_name);
// 	}
// }

// int main(int argc, char* argv[]) {
// 	Flags flags {};
// 	std::string archive_name;
// 	std::string file_path;
// 	nargparse::ArgumentParser parser = nargparse::CreateParser("hamarc");
// 	ConfigureParser(parser, flags, archive_name, file_path);

// 	std::vector<std::string> files;
// 	if(!nargparse::Parse(parser, argc, argv)) {
// 		nargparse::FreeParser(parser);
// 		return 1;
// 	}
// 	int files_count = nargparse::GetRepeatedCount(parser, "Files");
// 	for(int i = 0; i < files_count; ++i) {
// 		nargparse::GetRepeated(parser, "Files", i, &file_path);
// 		files.push_back(file_path);
// 	}

// 	nargparse::FreeParser(parser);
// 	return 0;
// }