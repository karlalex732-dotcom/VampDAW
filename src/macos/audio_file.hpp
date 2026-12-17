#pragma once
#include <filesystem>
#include <memory>
namespace pluto {struct Sample;std::shared_ptr<Sample> readMacAudio(const std::filesystem::path&);}
