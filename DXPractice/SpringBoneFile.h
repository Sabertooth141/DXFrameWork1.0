#pragma once
#include <string>
#include <vector>

#include "SpringBoneComponent.h"

// JSON file -> SpringBoneDesc
namespace SpringBoneFile
{
	struct Result
	{
		bool ok = false;
		bool fileFound = false;
		std::string message; // for the editor
		std::vector<std::string> warnings; // entries / values that were skipped
	};

	Result Load(const std::string& path, SpringBoneDesc& out);
	Result Save(const std::string& path, const SpringBoneDesc& desc);
}