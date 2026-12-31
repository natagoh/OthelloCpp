#include "Assets.h"
#include <filesystem>
#include <system_error>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {
	std::filesystem::path executableDir() {
#ifdef _WIN32
		wchar_t buffer[MAX_PATH];
		const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
		if (length > 0 && length < MAX_PATH) {
			return std::filesystem::path(buffer).parent_path();
		}
#else
		std::error_code error;
		const auto exe = std::filesystem::read_symlink("/proc/self/exe", error); // Linux
		if (!error) {
			return exe.parent_path();
		}
#endif
		return std::filesystem::current_path(); // fall back to the working directory
	}
}

std::string assetPath(const std::string& fileName) {
	static const std::filesystem::path assetsDir = executableDir() / "assets";
	return (assetsDir / fileName).string();
}
