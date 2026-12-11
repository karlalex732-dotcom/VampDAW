#pragma once
#include <filesystem>
#include <memory>
namespace vamp {struct Sample;std::shared_ptr<Sample> readMacAudio(const std::filesystem::path&);}
