#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <pl/Mod.hpp>

namespace {

constexpr std::string_view kTargetModule = "libminecraftpe.so";
constexpr std::size_t kMaxMapsLines = 200000;

struct MapsLine {
  std::uintptr_t start{};
  std::uintptr_t end{};
  std::string path;
};

struct MappedModule {
  std::uintptr_t base{};
  std::uintptr_t end{};
  [[nodiscard]] std::uintptr_t span() const noexcept { return end - base; }
};

// Pure: one line of /proc/self/maps, "start-end perms offset dev inode  path".
std::optional<MapsLine> parseMapsLine(const std::string &line) {
  unsigned long long start = 0;
  unsigned long long end = 0;
  int consumed = 0;
  const int matched = std::sscanf(
      line.c_str(), "%llx-%llx %*4s %*[0-9a-fA-F] %*s %*[0-9] %n", &start, &end,
      &consumed);
  if (matched != 2 || consumed <= 0 || end <= start) {
    return std::nullopt;
  }
  if (static_cast<std::size_t>(consumed) > line.size()) {
    return std::nullopt;
  }
  std::string path = line.substr(static_cast<std::size_t>(consumed));
  while (!path.empty() &&
         (path.back() == ' ' || path.back() == '\n' || path.back() == '\r')) {
    path.pop_back();
  }
  return MapsLine{static_cast<std::uintptr_t>(start),
                  static_cast<std::uintptr_t>(end), std::move(path)};
}

// Pure: true when the mapped path is exactly `name` or ends with "/name".
bool pathIsModule(std::string_view path, std::string_view name) {
  if (path.size() < name.size()) {
    return false;
  }
  if (path.substr(path.size() - name.size()) != name) {
    return false;
  }
  return path.size() == name.size() ||
         path[path.size() - name.size() - 1] == '/';
}

// Pure: lowest start and highest end over all mappings of `name`.
// This is the outer mapped span; gaps between mappings are included.
std::optional<MappedModule> findModule(const std::vector<std::string> &lines,
                                       std::string_view name) {
  std::optional<MappedModule> result;
  for (const auto &line : lines) {
    const auto parsed = parseMapsLine(line);
    if (!parsed || !pathIsModule(parsed->path, name)) {
      continue;
    }
    if (!result) {
      result = MappedModule{parsed->start, parsed->end};
    } else {
      result->base = std::min(result->base, parsed->start);
      result->end = std::max(result->end, parsed->end);
    }
  }
  return result;
}

std::optional<std::vector<std::string>> readSelfMaps() {
  std::ifstream in("/proc/self/maps");
  if (!in) {
    return std::nullopt;
  }
  std::vector<std::string> lines;
  std::string line;
  while (lines.size() < kMaxMapsLines && std::getline(in, line)) {
    lines.push_back(line);
  }
  return lines;
}

class ProbeMod {
public:
  static ProbeMod &instance() {
    static ProbeMod mod;
    return mod;
  }

  ProbeMod() : mSelf(ll::mod::NativeMod::current()) {}

  bool load() {
    if (mSelf == nullptr) {
      return false;
    }
    auto &log = mSelf->getLogger();
    log.info("load: id={} name={} version={}", mSelf->getId(),
             mSelf->getName(), mSelf->getVersion());
    log.info("load: library={}", mSelf->getLibraryPath().string());
    log.info("load: modDir={}", mSelf->getModDir().string());
    return true;
  }

  bool enable() {
    if (mSelf == nullptr) {
      return false;
    }
    auto &log = mSelf->getLogger();
    const auto lines = readSelfMaps();
    if (!lines) {
      log.warn("enable: cannot read /proc/self/maps");
      return true;
    }
    const auto module = findModule(*lines, kTargetModule);
    if (!module) {
      log.warn("enable: {} not found in /proc/self/maps", kTargetModule);
      return true;
    }
    log.info("enable: {} mapped {:#x}-{:#x} span={:#x}", kTargetModule,
             module->base, module->end, module->span());
    return true;
  }

  bool disable() {
    if (mSelf != nullptr) {
      mSelf->getLogger().info("disable");
    }
    return true;
  }

  bool unload() {
    if (mSelf != nullptr) {
      mSelf->getLogger().info("unload");
    }
    return true;
  }

private:
  ll::mod::NativeMod *mSelf;
};

} // namespace

PL_REGISTER_MOD(ProbeMod, ProbeMod::instance())
