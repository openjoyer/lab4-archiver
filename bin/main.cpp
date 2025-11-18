#include "../include/archive/archive_manager.hpp"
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

int main(int argc, char* argv[]) {
	// Flags flags;
	// char archive_name[1000];
	// char file_path[1000];
	// nargparse::ArgumentParser parser = nargparse::CreateParser("hamarc");
	// nargparse::AddFlag(parser, "-c", "--create", &flags.create, "create archive");
	// nargparse::AddFlag(parser, "-l", "--list", &flags.list, "list files from archive");
	// nargparse::AddArgument(parser, "-f", "--file", &archive_name, "File");
	// nargparse::AddArgument(parser, &file_path, "Files");

	// std::vector<std::string> files;
	// if(!nargparse::Parse(parser, argc, argv)) {
	// 	std::cout << "AAAAAA" << std::endl;
	// 	return 1;
	// }
	// int files_count = nargparse::GetRepeatedCount(parser, "Files");
	// for(int i = 0; i < files_count; ++i) {
	// 	nargparse::GetRepeated(parser, "Files", i, &file_path);
	// 	files.push_back(file_path);
	// 	std::cout << file_path << std::endl;
	// }
	ArchiveManager manager;
	std::string archname = "archive1.ham";

	// std::vector<std::string> files = {"/Users/openjoyer/a.txt", "/Users/openjoyer/pig.jpg","/Users/openjoyer/b.txt"};
	// manager.CreateArchive(archname, files);

	// manager.GetFilesList("/Users/openjoyer/Прога/C++/prog/labwork4-openjoyer/archive1.ham");

	// // std::vector<std::string> files ={"/Users/openjoyer/pig.jpg"};
	// // manager.ExtractFile(archname);

	// // std::vector<std::string> files = {"/Users/openjoyer/b.txt"};
	// // manager.AppendFile(archname, files);

	// manager.DeleteFile(archname, "/Users/openjoyer/pig.jpg");
	// manager.DeleteFile(archname, "/Users/openjoyer/b.txt");

	// manager.GetFilesList("/Users/openjoyer/Прога/C++/prog/labwork4-openjoyer/archive1.ham");

	return 0;
}
