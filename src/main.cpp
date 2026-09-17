#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "SkeletonData.h"

namespace {

enum class SpineVersion {
    Version35,
    Version36,
    Version37,
    Version38,
    Version40,
    Version41,
    Version42,
    Invalid
};

enum class Command {
    List,
    Search,
    Create,
    Delete,
    Freeze,
    Rename,
    Swap,
    Copy,
    Replace,
    Scale,
    Map,
    TimeDiff,
    Restore,
    Invalid
};

struct NamePair {
    std::string first;
    std::string second;
};

struct ScaleRecord {
    std::string name;
    float factor;
};

Command parseCommand(const std::string& name) {
    if (name == "list") return Command::List;
    if (name == "search") return Command::Search;
    if (name == "create") return Command::Create;
    if (name == "delete") return Command::Delete;
    if (name == "freeze") return Command::Freeze;
    if (name == "rename") return Command::Rename;
    if (name == "swap") return Command::Swap;
    if (name == "copy") return Command::Copy;
    if (name == "replace") return Command::Replace;
    if (name == "scale") return Command::Scale;
    if (name == "map") return Command::Map;
    if (name == "time-diff") return Command::TimeDiff;
    if (name == "restore") return Command::Restore;
    return Command::Invalid;
}

const char* commandName(Command command) {
    switch (command) {
        case Command::List: return "list";
        case Command::Search: return "search";
        case Command::Create: return "create";
        case Command::Delete: return "delete";
        case Command::Freeze: return "freeze";
        case Command::Rename: return "rename";
        case Command::Swap: return "swap";
        case Command::Copy: return "copy";
        case Command::Replace: return "replace";
        case Command::Scale: return "scale";
        case Command::Map: return "map";
        case Command::TimeDiff: return "time-diff";
        case Command::Restore: return "restore";
        default: return "";
    }
}

void printUsage(const char* executable) {
    std::cout << "SpineAnimationTool\n\n"
              << "Usage:\n"
              << "  " << executable << " list --input <input.skel> [--output <output.txt>] [--duration]\n"
              << "  " << executable << " search --input <input.skel> --pattern <pattern> [--pattern <pattern> ...] [--output <output.txt>] [--duration]\n"
              << "  " << executable << " create --input <input.skel> --output <output.skel> --names <names.txt>\n"
              << "  " << executable << " delete --input <input.skel> --output <output.skel> --names <names.txt>\n"
              << "  " << executable << " freeze --input <input.skel> --output <output.skel> --names <names.txt>\n"
              << "  " << executable << " rename --input <input.skel> --output <output.skel> --pairs <pairs.txt>\n"
              << "  " << executable << " swap --input <input.skel> --output <output.skel> --pairs <pairs.txt>\n"
              << "  " << executable << " copy --input <input.skel> --output <output.skel> --pairs <pairs.txt>\n"
              << "  " << executable << " replace --input <input.skel> --output <output.skel> --pairs <pairs.txt>\n"
              << "  " << executable << " scale --input <input.skel> --output <output.skel> --scales <scales.txt>\n"
              << "  " << executable << " map --input <input.skel> --output <output.skel> --pairs <pairs.txt>\n"
              << "  " << executable << " time-diff --input <input.skel> --reference <reference.skel> --diff-output <diff.txt> [--scales-output <scales.txt>]\n"
              << "  " << executable << " restore --source <source.skel> --target <target.skel> --output <output.skel> --names <names.txt>\n"
              << "  " << executable << " --help\n\n"
              << "Use \"<command> --help\" for command-specific help.\n"
              << "Unary record:  \"animation_name\"\n"
              << "Pair record:   \"old_name\", \"new_name\"\n"
              << "Search patterns support '*' for any sequence and '?' for one character.\n";
}

void printCommandUsage(const char* executable, Command command) {
    switch (command) {
        case Command::List:
            std::cout << "Usage: " << executable
                      << " list --input <input.skel> [--output <output.txt>] [--duration]\n";
            break;
        case Command::Search:
            std::cout << "Usage: " << executable
                      << " search --input <input.skel> --pattern <pattern> [--pattern <pattern> ...]"
                      << " [--output <output.txt>] [--duration]\n"
                      << "Patterns are case-sensitive and use '*' for any sequence and '?' for one character.\n";
            break;
        case Command::Create:
        case Command::Delete:
        case Command::Freeze:
            std::cout << "Usage: " << executable << ' ' << commandName(command)
                      << " --input <input.skel> --output <output.skel> --names <names.txt>\n";
            break;
        case Command::Rename:
        case Command::Swap:
        case Command::Copy:
        case Command::Replace:
            std::cout << "Usage: " << executable << ' ' << commandName(command)
                      << " --input <input.skel> --output <output.skel> --pairs <pairs.txt>\n";
            break;
        case Command::Scale:
            std::cout << "Usage: " << executable
                      << " scale --input <input.skel> --output <output.skel> --scales <scales.txt>\n";
            break;
        case Command::Map:
            std::cout << "Usage: " << executable
                      << " map --input <input.skel> --output <output.skel> --pairs <pairs.txt>\n";
            break;
        case Command::TimeDiff:
            std::cout << "Usage: " << executable
                      << " time-diff --input <input.skel> --reference <reference.skel>"
                      << " --diff-output <diff.txt> [--scales-output <scales.txt>]\n";
            break;
        case Command::Restore:
            std::cout << "Usage: " << executable
                      << " restore --source <source.skel> --target <target.skel>"
                      << " --output <output.skel> --names <names.txt>\n";
            break;
        default:
            printUsage(executable);
            break;
    }
}

std::string versionName(SpineVersion version) {
    switch (version) {
        case SpineVersion::Version35: return "3.5";
        case SpineVersion::Version36: return "3.6";
        case SpineVersion::Version37: return "3.7";
        case SpineVersion::Version38: return "3.8";
        case SpineVersion::Version40: return "4.0";
        case SpineVersion::Version41: return "4.1";
        case SpineVersion::Version42: return "4.2";
        default: return "unknown";
    }
}

SpineVersion detectVersion(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return SpineVersion::Invalid;

    char buffer[256] = {};
    input.read(buffer, sizeof(buffer));
    std::string header(buffer, static_cast<size_t>(input.gcount()));
    std::smatch match;
    static const std::regex pattern(R"((\d+)\.(\d+)\.(\d+))");
    if (!std::regex_search(header, match, pattern)) return SpineVersion::Invalid;

    const std::string majorMinor = match[1].str() + "." + match[2].str();
    if (majorMinor == "3.5") return SpineVersion::Version35;
    if (majorMinor == "3.6") return SpineVersion::Version36;
    if (majorMinor == "3.7") return SpineVersion::Version37;
    if (majorMinor == "3.8") return SpineVersion::Version38;
    if (majorMinor == "4.0") return SpineVersion::Version40;
    if (majorMinor == "4.1") return SpineVersion::Version41;
    if (majorMinor == "4.2") return SpineVersion::Version42;
    return SpineVersion::Invalid;
}

bool readSkeleton(const std::string& path, SpineVersion version, SkeletonData& data) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::cerr << "Error: cannot open input skeleton: " << path << "\n";
        return false;
    }

    Binary bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    switch (version) {
        case SpineVersion::Version35: data = spine35::readBinaryData(bytes); return true;
        case SpineVersion::Version36: data = spine36::readBinaryData(bytes); return true;
        case SpineVersion::Version37: data = spine37::readBinaryData(bytes); return true;
        case SpineVersion::Version38: data = spine38::readBinaryData(bytes); return true;
        case SpineVersion::Version40: data = spine40::readBinaryData(bytes); return true;
        case SpineVersion::Version41: data = spine41::readBinaryData(bytes); return true;
        case SpineVersion::Version42: data = spine42::readBinaryData(bytes); return true;
        default: return false;
    }
}

bool writeSkeleton(const std::string& path, SpineVersion version, SkeletonData& data) {
    Binary bytes;
    switch (version) {
        case SpineVersion::Version35: bytes = spine35::writeBinaryData(data); break;
        case SpineVersion::Version36: bytes = spine36::writeBinaryData(data); break;
        case SpineVersion::Version37: bytes = spine37::writeBinaryData(data); break;
        case SpineVersion::Version38: bytes = spine38::writeBinaryData(data); break;
        case SpineVersion::Version40: bytes = spine40::writeBinaryData(data); break;
        case SpineVersion::Version41: bytes = spine41::writeBinaryData(data); break;
        case SpineVersion::Version42: bytes = spine42::writeBinaryData(data); break;
        default: return false;
    }

    std::ofstream output(path, std::ios::binary);
    if (!output) {
        std::cerr << "Error: cannot create output skeleton: " << path << "\n";
        return false;
    }
    output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return output.good();
}

bool parseQuotedName(const std::string& line, std::string& name) {
    if (line.size() < 2 || line.front() != '"' || line.back() != '"') return false;
    name = line.substr(1, line.size() - 2);
    return name.find('"') == std::string::npos;
}

bool parsePair(const std::string& line, NamePair& pair) {
    const size_t separator = line.find("\", \"");
    if (separator == std::string::npos || separator == 0 || separator + 4 > line.size()) return false;
    if (line.front() != '"' || line.back() != '"') return false;

    pair.first = line.substr(1, separator - 1);
    pair.second = line.substr(separator + 4, line.size() - separator - 5);
    return !pair.first.empty() && !pair.second.empty()
        && pair.first.find('"') == std::string::npos
        && pair.second.find('"') == std::string::npos;
}

template <typename T, typename Parser>
bool readRecords(const std::string& path, std::vector<T>& records, Parser parser, const char* expected) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::cerr << "Error: cannot open operation file: " << path << "\n";
        return false;
    }

    std::string line;
    size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        T record;
        if (!parser(line, record)) {
            std::cerr << "Error: invalid " << expected << " record at " << path
                      << ":" << lineNumber << "\n";
            return false;
        }
        records.push_back(std::move(record));
    }
    if (input.bad()) {
        std::cerr << "Error: failed while reading operation file: " << path << "\n";
        return false;
    }
    return true;
}

bool contains(const std::set<std::string>& names, const std::string& name) {
    return names.find(name) != names.end();
}

std::set<std::string> animationNames(const SkeletonData& data) {
    std::set<std::string> names;
    for (const auto& animation : data.animations) names.insert(animation.name);
    return names;
}

bool applyCreate(SkeletonData& data, const std::vector<std::string>& names) {
    auto existing = animationNames(data);
    for (const auto& name : names) {
        if (name.empty() || !existing.insert(name).second) {
            std::cerr << "Error: animation already exists or name is empty: \"" << name << "\"\n";
            return false;
        }
    }
    for (const auto& name : names) {
        Animation animation;
        animation.name = name;
        data.animations.push_back(std::move(animation));
    }
    return true;
}

bool applyDelete(SkeletonData& data, const std::vector<std::string>& names) {
    const auto existing = animationNames(data);
    std::set<std::string> requested;
    for (const auto& name : names) {
        if (!contains(existing, name) || !requested.insert(name).second) {
            std::cerr << "Error: animation does not exist or was listed twice: \"" << name << "\"\n";
            return false;
        }
    }
    data.animations.erase(
        std::remove_if(data.animations.begin(), data.animations.end(),
                       [&requested](const Animation& animation) {
                           return contains(requested, animation.name);
                       }),
        data.animations.end());
    return true;
}

float animationDuration(const Animation& animation);
std::string formatNumber(float value);

void keepFrameZero(Timeline& timeline) {
    const auto frame = std::find_if(timeline.begin(), timeline.end(),
                                    [](const TimelineFrame& frame) { return frame.time == 0.0f; });
    if (frame == timeline.end()) {
        timeline.clear();
        return;
    }
    timeline.erase(frame + 1, timeline.end());
    timeline.erase(timeline.begin(), frame);
}

void freezeAnimation(Animation& animation) {
    const auto freeze = [](Timeline& timeline) { keepFrameZero(timeline); };
    const auto freezeMulti = [&freeze](MultiTimeline& timelines) {
        for (auto& entry : timelines) freeze(entry.second);
    };
    for (auto& entry : animation.slots) freezeMulti(entry.second);
    for (auto& entry : animation.bones) freezeMulti(entry.second);
    for (auto& entry : animation.ik) freeze(entry.second);
    for (auto& entry : animation.transform) freeze(entry.second);
    for (auto& entry : animation.path) freezeMulti(entry.second);
    for (auto& entry : animation.physics) freezeMulti(entry.second);
    for (auto& skin : animation.attachments)
        for (auto& slot : skin.second)
            for (auto& attachment : slot.second) freezeMulti(attachment.second);
    freeze(animation.drawOrder);
    freeze(animation.events);
}

bool applyFreeze(SkeletonData& data, const std::vector<std::string>& names) {
    const auto existing = animationNames(data);
    std::set<std::string> requested;
    for (const auto& name : names) {
        if (!contains(existing, name) || !requested.insert(name).second) {
            std::cerr << "Error: animation does not exist or was listed twice: \""
                      << name << "\"\n";
            return false;
        }
    }
    for (const auto& name : names) {
        const auto it = std::find_if(data.animations.begin(), data.animations.end(),
                                     [&name](const Animation& animation) {
                                         return animation.name == name;
                                     });
        const float before = animationDuration(*it);
        freezeAnimation(*it);
        std::cout << '\"' << name << "\": " << formatNumber(before)
                  << " -> " << formatNumber(animationDuration(*it)) << "\n";
    }
    return true;
}

bool applyRename(SkeletonData& data, const std::vector<NamePair>& pairs) {
    const auto existing = animationNames(data);
    std::set<std::string> sources;
    std::set<std::string> targets;
    std::map<std::string, std::string> replacements;

    for (const auto& pair : pairs) {
        if (!contains(existing, pair.first) || !sources.insert(pair.first).second
            || !targets.insert(pair.second).second) {
            std::cerr << "Error: invalid or duplicate rename pair: \"" << pair.first
                      << "\", \"" << pair.second << "\"\n";
            return false;
        }
        replacements[pair.first] = pair.second;
    }
    for (const auto& pair : pairs) {
        if (contains(existing, pair.second)) {
            std::cerr << "Error: rename target already exists: \"" << pair.second << "\"\n";
            return false;
        }
    }
    for (auto& animation : data.animations) {
        const auto it = replacements.find(animation.name);
        if (it != replacements.end()) animation.name = it->second;
    }
    return true;
}

bool applySwap(SkeletonData& data, const std::vector<NamePair>& pairs) {
    const auto existing = animationNames(data);
    std::set<std::string> names;
    std::map<std::string, std::string> replacements;

    for (const auto& pair : pairs) {
        if (!contains(existing, pair.first) || !contains(existing, pair.second)
            || pair.first == pair.second || !names.insert(pair.first).second
            || !names.insert(pair.second).second) {
            std::cerr << "Error: invalid or overlapping swap pair: \"" << pair.first
                      << "\", \"" << pair.second << "\"\n";
            return false;
        }
        replacements[pair.first] = pair.second;
        replacements[pair.second] = pair.first;
    }

    for (auto& animation : data.animations) {
        const auto it = replacements.find(animation.name);
        if (it != replacements.end()) animation.name = it->second;
    }
    return true;
}

bool applyCopy(SkeletonData& data, const std::vector<NamePair>& pairs) {
    const auto existing = animationNames(data);
    std::set<std::string> targets;
    std::vector<Animation> copies;
    for (const auto& pair : pairs) {
        if (!contains(existing, pair.first) || contains(existing, pair.second)
            || !targets.insert(pair.second).second) {
            std::cerr << "Error: invalid or conflicting copy pair: \"" << pair.first
                      << "\", \"" << pair.second << "\"\n";
            return false;
        }
        const auto it = std::find_if(data.animations.begin(), data.animations.end(),
                                     [&pair](const Animation& animation) {
                                         return animation.name == pair.first;
                                     });
        Animation copy = *it;
        copy.name = pair.second;
        copies.push_back(std::move(copy));
    }
    for (auto& copy : copies) data.animations.push_back(std::move(copy));
    return true;
}

bool applyReplace(SkeletonData& data, const std::vector<NamePair>& pairs) {
    const auto existing = animationNames(data);
    std::set<std::string> targets;
    std::vector<std::pair<size_t, Animation>> replacements;
    replacements.reserve(pairs.size());

    for (const auto& pair : pairs) {
        if (!contains(existing, pair.first) || !contains(existing, pair.second)
            || pair.first == pair.second || !targets.insert(pair.second).second) {
            std::cerr << "Error: invalid or duplicate replace pair: \"" << pair.first
                      << "\", \"" << pair.second << "\"\n";
            return false;
        }
        const auto source = std::find_if(data.animations.begin(), data.animations.end(),
                                         [&pair](const Animation& animation) {
                                             return animation.name == pair.first;
                                         });
        const auto target = std::find_if(data.animations.begin(), data.animations.end(),
                                         [&pair](const Animation& animation) {
                                             return animation.name == pair.second;
                                         });
        Animation replacement = *source;
        replacement.name = pair.second;
        replacements.emplace_back(static_cast<size_t>(target - data.animations.begin()),
                                  std::move(replacement));
    }

    for (auto& replacement : replacements)
        data.animations[replacement.first] = std::move(replacement.second);
    return true;
}

bool applyRestore(SkeletonData& target, const SkeletonData& source,
                  const std::vector<std::string>& names) {
    const auto sourceNames = animationNames(source);
    const auto targetNames = animationNames(target);
    std::set<std::string> requested;
    std::vector<Animation> restored;
    restored.reserve(names.size());

    for (const auto& name : names) {
        if (!contains(sourceNames, name) || contains(targetNames, name)
            || !requested.insert(name).second) {
            std::cerr << "Error: source animation is missing, target animation already exists, "
                      << "or name was listed twice: \"" << name << "\"\n";
            return false;
        }
        const auto sourceAnimation = std::find_if(
            source.animations.begin(), source.animations.end(),
            [&name](const Animation& animation) { return animation.name == name; });
        restored.push_back(*sourceAnimation);
    }

    for (auto& animation : restored) target.animations.push_back(std::move(animation));
    return true;
}

bool applyMap(SkeletonData& data, const std::vector<NamePair>& pairs) {
    const auto existing = animationNames(data);
    std::set<std::string> targets;
    std::vector<Animation> result;
    result.reserve(pairs.size());

    for (const auto& pair : pairs) {
        if (!contains(existing, pair.first) || !targets.insert(pair.second).second) {
            std::cerr << "Error: invalid or conflicting map pair: \"" << pair.first
                      << "\", \"" << pair.second << "\"\n";
            return false;
        }
        const auto it = std::find_if(data.animations.begin(), data.animations.end(),
                                     [&pair](const Animation& animation) {
                                         return animation.name == pair.first;
                                     });
        Animation mapped = *it;
        mapped.name = pair.second;
        result.push_back(std::move(mapped));
    }
    data.animations = std::move(result);
    return true;
}

float animationDuration(const Animation& animation) {
    float duration = 0.0f;
    const auto collect = [&duration](const Timeline& timeline) {
        if (!timeline.empty()) duration = std::max(duration, timeline.back().time);
    };
    const auto collectMulti = [&collect](const MultiTimeline& timelines) {
        for (const auto& entry : timelines) collect(entry.second);
    };
    for (const auto& entry : animation.slots) collectMulti(entry.second);
    for (const auto& entry : animation.bones) collectMulti(entry.second);
    for (const auto& entry : animation.ik) collect(entry.second);
    for (const auto& entry : animation.transform) collect(entry.second);
    for (const auto& entry : animation.path) collectMulti(entry.second);
    for (const auto& entry : animation.physics) collectMulti(entry.second);
    for (const auto& skin : animation.attachments)
        for (const auto& slot : skin.second)
            for (const auto& attachment : slot.second) collectMulti(attachment.second);
    collect(animation.drawOrder);
    collect(animation.events);
    return duration;
}

std::string formatNumber(float value) {
    std::ostringstream out;
    out << std::setprecision(6) << value;
    return out.str();
}

std::string formatFrames(float frames) {
    const float rounded = std::round(frames);
    if (std::fabs(frames - rounded) < 0.01f)
        return std::to_string(static_cast<long long>(rounded));
    return formatNumber(frames);
}

void writeListEntry(std::ostream& output, const Animation& animation,
                    bool showDuration, float fps) {
    output << '"' << animation.name << '"';
    if (showDuration) {
        const float duration = animationDuration(animation);
        output << ", " << formatNumber(duration) << ", " << formatFrames(duration * fps);
    }
    output << '\n';
}

std::string signedNumber(const std::string& formatted, float value) {
    return value > 0.0f ? "+" + formatted : formatted;
}

bool writeTimeDiffReport(const std::string& path, const std::string& scalesPath,
                         const SkeletonData& input, const SkeletonData& reference) {
    std::map<std::string, float> referenceDurations;
    for (const auto& animation : reference.animations)
        referenceDurations[animation.name] = animationDuration(animation);

    const float fps = reference.fps > 0.0f ? reference.fps : 30.0f;
    std::ofstream output(path);
    if (!output) {
        std::cerr << "Error: cannot create duration report: " << path << "\n";
        return false;
    }

    std::ofstream scales;
    if (!scalesPath.empty()) {
        scales.open(scalesPath);
        if (!scales) {
            std::cerr << "Error: cannot create scales output: " << scalesPath << "\n";
            return false;
        }
    }

    for (const auto& animation : input.animations) {
        const auto referenceIt = referenceDurations.find(animation.name);
        if (referenceIt == referenceDurations.end()) continue;

        const float inputDuration = animationDuration(animation);
        const float referenceDuration = referenceIt->second;
        float delta = inputDuration - referenceDuration;
        float frames = delta * fps;
        if (std::fabs(frames) < 0.01f) { delta = 0.0f; frames = 0.0f; }
        output << '"' << animation.name << "\", "
               << signedNumber(formatNumber(delta), delta)
               << ", " << signedNumber(formatFrames(frames), frames) << '\n';

        if (scales.is_open()) {
            const float factor = inputDuration > 0.0f
                ? referenceDuration / inputDuration
                : referenceDuration == 0.0f
                    ? 1.0f
                    : std::numeric_limits<float>::infinity();
            scales << '"' << animation.name << "\", ";
            if (std::isinf(factor)) scales << "inf\n";
            else scales << formatNumber(factor) << '\n';
        }
    }
    return output.good() && (!scales.is_open() || scales.good());
}

bool parseFactor(const std::string& text, float& factor) {
    try {
        size_t pos = 0;
        factor = std::stof(text, &pos);
        return pos == text.size() && factor >= 0.0f;
    } catch (...) {
        return false;
    }
}

bool parseScale(const std::string& line, ScaleRecord& record) {
    const size_t separator = line.find("\", ");
    if (separator == std::string::npos || separator == 0 || line.front() != '"') return false;
    record.name = line.substr(1, separator - 1);
    if (record.name.empty() || record.name.find('"') != std::string::npos) return false;
    return parseFactor(line.substr(separator + 3), record.factor);
}

bool loadScales(const std::string& path, std::vector<ScaleRecord>& records) {
    return readRecords<ScaleRecord>(path, records,
        [](const std::string& line, ScaleRecord& record) { return parseScale(line, record); },
        "scale");
}

void scaleAnimation(Animation& animation, float factor) {
    if (factor == 0.0f) {
        freezeAnimation(animation);
        return;
    }
    const auto scale = [factor](Timeline& timeline) {
        for (auto& frame : timeline) frame.time *= factor;
    };
    const auto scaleMulti = [&scale](MultiTimeline& timelines) {
        for (auto& entry : timelines) scale(entry.second);
    };
    for (auto& entry : animation.slots) scaleMulti(entry.second);
    for (auto& entry : animation.bones) scaleMulti(entry.second);
    for (auto& entry : animation.ik) scale(entry.second);
    for (auto& entry : animation.transform) scale(entry.second);
    for (auto& entry : animation.path) scaleMulti(entry.second);
    for (auto& entry : animation.physics) scaleMulti(entry.second);
    for (auto& skin : animation.attachments)
        for (auto& slot : skin.second)
            for (auto& attachment : slot.second) scaleMulti(attachment.second);
    scale(animation.drawOrder);
    scale(animation.events);
}

bool applyScale(SkeletonData& data, const std::vector<ScaleRecord>& records) {
    const auto existing = animationNames(data);
    std::set<std::string> requested;
    for (const auto& record : records) {
        if (!contains(existing, record.name) || !requested.insert(record.name).second) {
            std::cerr << "Error: animation does not exist or was listed twice: \""
                      << record.name << "\"\n";
            return false;
        }
    }
    for (const auto& record : records) {
        if (record.factor == 1.0f) continue;
        if (std::isinf(record.factor)) {
            std::cerr << "Warning: skipping scale for \"" << record.name
                      << "\" because the factor is infinite\n";
            continue;
        }
        const auto it = std::find_if(data.animations.begin(), data.animations.end(),
                                     [&record](const Animation& animation) {
                                         return animation.name == record.name;
                                     });
        const float before = animationDuration(*it);
        scaleAnimation(*it, record.factor);
        std::cout << '"' << record.name << "\": " << formatNumber(before)
                  << " -> " << formatNumber(animationDuration(*it)) << "\n";
    }
    return true;
}

using AnimationList = std::vector<const Animation*>;

void writeAnimationList(std::ostream& output, const AnimationList& animations,
                        bool showDuration, float fps, bool quoteNames) {
    for (const Animation* animation : animations) {
        if (showDuration || quoteNames) writeListEntry(output, *animation, showDuration, fps);
        else output << animation->name << '\n';
    }
}

bool writeNames(const std::string& path, const AnimationList& animations, bool showDuration,
                float fps) {
    std::ofstream output(path);
    if (!output) {
        std::cerr << "Error: cannot create list output: " << path << "\n";
        return false;
    }
    writeAnimationList(output, animations, showDuration, fps, true);
    return output.good();
}

bool wildcardMatch(const std::string& text, const std::string& pattern) {
    size_t textIndex = 0;
    size_t patternIndex = 0;
    size_t starIndex = std::string::npos;
    size_t starMatchIndex = 0;

    while (textIndex < text.size()) {
        if (patternIndex < pattern.size()
            && (pattern[patternIndex] == '?' || pattern[patternIndex] == text[textIndex])) {
            ++textIndex;
            ++patternIndex;
        } else if (patternIndex < pattern.size() && pattern[patternIndex] == '*') {
            starIndex = patternIndex++;
            starMatchIndex = textIndex;
        } else if (starIndex != std::string::npos) {
            patternIndex = starIndex + 1;
            textIndex = ++starMatchIndex;
        } else {
            return false;
        }
    }

    while (patternIndex < pattern.size() && pattern[patternIndex] == '*') ++patternIndex;
    return patternIndex == pattern.size();
}

AnimationList selectAnimations(const SkeletonData& data,
                               const std::vector<std::string>& patterns) {
    AnimationList selected;
    for (const auto& animation : data.animations) {
        const bool matched = std::any_of(
            patterns.begin(), patterns.end(),
            [&animation](const std::string& pattern) {
                return wildcardMatch(animation.name, pattern);
            });
        if (matched) selected.push_back(&animation);
    }
    return selected;
}

bool loadNames(const std::string& path, std::vector<std::string>& names) {
    return readRecords<std::string>(path, names,
        [](const std::string& line, std::string& name) {
            return parseQuotedName(line, name) && !name.empty();
        }, "name");
}

bool loadPairs(const std::string& path, std::vector<NamePair>& pairs) {
    return readRecords<NamePair>(path, pairs,
        [](const std::string& line, NamePair& pair) { return parsePair(line, pair); }, "pair");
}

bool requireSkelPath(const std::string& path) {
    if (std::filesystem::path(path).extension() != ".skel") {
        std::cerr << "Error: only .skel files are supported: " << path << "\n";
        return false;
    }
    return true;
}

int modify(const std::string& operation, const std::string& inputPath,
           const std::string& outputPath, const std::string& operationPath) {
    if (!requireSkelPath(inputPath) || !requireSkelPath(outputPath)) return 1;
    const SpineVersion version = detectVersion(inputPath);
    if (version == SpineVersion::Invalid) {
        std::cerr << "Error: could not detect Spine version from " << inputPath << "\n";
        return 1;
    }

    SkeletonData data;
    try {
        if (!readSkeleton(inputPath, version, data)) {
            std::cerr << "Error: unsupported Spine version\n";
            return 1;
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: failed to read skeleton: " << error.what() << "\n";
        return 1;
    }

    bool success = false;
    if (operation == "create" || operation == "delete" || operation == "freeze") {
        std::vector<std::string> names;
        if (!loadNames(operationPath, names)) return 1;
        if (operation == "create") success = applyCreate(data, names);
        else if (operation == "delete") success = applyDelete(data, names);
        else success = applyFreeze(data, names);
    } else if (operation == "scale") {
        std::vector<ScaleRecord> records;
        if (!loadScales(operationPath, records)) return 1;
        success = applyScale(data, records);
    } else {
        std::vector<NamePair> pairs;
        if (!loadPairs(operationPath, pairs)) return 1;
        if (operation == "rename") success = applyRename(data, pairs);
        else if (operation == "swap") success = applySwap(data, pairs);
        else if (operation == "copy") success = applyCopy(data, pairs);
        else if (operation == "replace") success = applyReplace(data, pairs);
        else if (operation == "map") success = applyMap(data, pairs);
    }
    if (!success) return 1;

    try {
        if (!writeSkeleton(outputPath, version, data)) return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: failed to write skeleton: " << error.what() << "\n";
        return 1;
    }

    std::cout << operation << " completed for Spine " << versionName(version)
              << ": " << data.animations.size() << " animations\n";
    return 0;
}

struct CliOptions {
    Command command = Command::Invalid;
    std::set<std::string> supplied;
    std::string inputPath;
    std::string outputPath;
    std::string namesPath;
    std::string pairsPath;
    std::string scalesPath;
    std::string referencePath;
    std::string diffPath;
    std::string sourcePath;
    std::string targetPath;
    std::vector<std::string> patterns;
    bool showDuration = false;
};

bool readOptionValue(int argc, char** argv, int& index, const std::string& option,
                     std::string& target, CliOptions& options, std::string& error) {
    if (!options.supplied.insert(option).second) {
        error = "option '--" + option + "' may only be specified once";
        return false;
    }
    if (++index >= argc) {
        error = "option '--" + option + "' requires a value";
        return false;
    }
    target = argv[index];
    if (target.empty()) {
        error = "option '--" + option + "' requires a non-empty value";
        return false;
    }
    return true;
}

bool parseCommandLine(int argc, char** argv, CliOptions& options, std::string& error) {
    for (int index = 2; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--duration") {
            if (!options.supplied.insert("duration").second) {
                error = "option '--duration' may only be specified once";
                return false;
            }
            options.showDuration = true;
        } else if (argument == "--pattern") {
            options.supplied.insert("pattern");
            if (++index >= argc) {
                error = "option '--pattern' requires a value";
                return false;
            }
            options.patterns.emplace_back(argv[index]);
            if (options.patterns.back().empty()) {
                error = "option '--pattern' requires a non-empty value";
                return false;
            }
        } else if (argument == "--input") {
            if (!readOptionValue(argc, argv, index, "input", options.inputPath, options, error)) return false;
        } else if (argument == "--output") {
            if (!readOptionValue(argc, argv, index, "output", options.outputPath, options, error)) return false;
        } else if (argument == "--names") {
            if (!readOptionValue(argc, argv, index, "names", options.namesPath, options, error)) return false;
        } else if (argument == "--pairs") {
            if (!readOptionValue(argc, argv, index, "pairs", options.pairsPath, options, error)) return false;
        } else if (argument == "--scales") {
            if (!readOptionValue(argc, argv, index, "scales", options.scalesPath, options, error)) return false;
        } else if (argument == "--scales-output") {
            if (!readOptionValue(argc, argv, index, "scales-output", options.scalesPath, options, error)) return false;
        } else if (argument == "--reference") {
            if (!readOptionValue(argc, argv, index, "reference", options.referencePath, options, error)) return false;
        } else if (argument == "--diff-output") {
            if (!readOptionValue(argc, argv, index, "diff-output", options.diffPath, options, error)) return false;
        } else if (argument == "--source") {
            if (!readOptionValue(argc, argv, index, "source", options.sourcePath, options, error)) return false;
        } else if (argument == "--target") {
            if (!readOptionValue(argc, argv, index, "target", options.targetPath, options, error)) return false;
        } else {
            error = "unknown option '" + argument + "'";
            return false;
        }
    }
    return true;
}

bool validateCommand(const CliOptions& options, std::string& error) {
    std::set<std::string> allowed;
    switch (options.command) {
        case Command::List:
            allowed = {"input", "output", "duration"};
            break;
        case Command::Search:
            allowed = {"input", "output", "duration", "pattern"};
            break;
        case Command::Create:
        case Command::Delete:
        case Command::Freeze:
            allowed = {"input", "output", "names"};
            break;
        case Command::Rename:
        case Command::Swap:
        case Command::Copy:
        case Command::Replace:
            allowed = {"input", "output", "pairs"};
            break;
        case Command::Scale:
            allowed = {"input", "output", "scales"};
            break;
        case Command::Map:
            allowed = {"input", "output", "pairs"};
            break;
        case Command::TimeDiff:
            allowed = {"input", "reference", "diff-output", "scales-output"};
            break;
        case Command::Restore:
            allowed = {"source", "target", "output", "names"};
            break;
        default:
            error = "invalid command";
            return false;
    }

    for (const auto& option : options.supplied) {
        if (!allowed.contains(option)) {
            error = "option '--" + option + "' is not valid for '"
                + commandName(options.command) + "'";
            return false;
        }
    }

    const auto require = [&error](const std::string& value, const char* option) {
        if (!value.empty()) return true;
        error = std::string("option '--") + option + "' is required";
        return false;
    };

    if (options.command == Command::Restore) {
        if (!require(options.sourcePath, "source")
            || !require(options.targetPath, "target")
            || !require(options.outputPath, "output")
            || !require(options.namesPath, "names")) return false;
        return true;
    }

    if (options.command == Command::TimeDiff) {
        return require(options.inputPath, "input")
            && require(options.referencePath, "reference")
            && require(options.diffPath, "diff-output");
    }

    if (!require(options.inputPath, "input")) return false;
    if (options.command != Command::List && options.command != Command::Search
        && !require(options.outputPath, "output")) return false;

    if (options.command == Command::List) return true;

    if (options.command == Command::Search) {
        if (options.patterns.empty()) {
            error = "at least one '--pattern' is required";
            return false;
        }
        return true;
    }

    if (options.command == Command::Create || options.command == Command::Delete
        || options.command == Command::Freeze) {
        return require(options.namesPath, "names");
    }

    if (options.command == Command::Rename || options.command == Command::Swap
        || options.command == Command::Copy || options.command == Command::Replace
        || options.command == Command::Map) {
        if (!require(options.pairsPath, "pairs")) return false;
    }

    if (options.command == Command::Scale)
        return require(options.scalesPath, "scales");

    return true;
}

int runListOrSearch(const CliOptions& options) {
    if (!requireSkelPath(options.inputPath)) return 1;
    const SpineVersion version = detectVersion(options.inputPath);
    if (version == SpineVersion::Invalid) {
        std::cerr << "Error: could not detect Spine version from " << options.inputPath << "\n";
        return 1;
    }

    SkeletonData data;
    try {
        if (!readSkeleton(options.inputPath, version, data)) return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: failed to read skeleton: " << error.what() << "\n";
        return 1;
    }

    AnimationList animations;
    if (options.command == Command::Search) {
        animations = selectAnimations(data, options.patterns);
        if (animations.empty()) {
            std::cerr << "Error: no animations matched the search pattern(s)\n";
            return 1;
        }
    } else {
        animations.reserve(data.animations.size());
        for (const auto& animation : data.animations) animations.push_back(&animation);
    }

    const float fps = data.fps > 0.0f ? data.fps : 30.0f;
    writeAnimationList(std::cout, animations, options.showDuration, fps, false);
    if (!options.outputPath.empty()
        && !writeNames(options.outputPath, animations, options.showDuration, fps)) return 1;
    return 0;
}

int runTimeDiff(const CliOptions& options) {
    if (!requireSkelPath(options.inputPath) || !requireSkelPath(options.referencePath)) return 1;

    const SpineVersion inputVersion = detectVersion(options.inputPath);
    const SpineVersion referenceVersion = detectVersion(options.referencePath);
    if (inputVersion == SpineVersion::Invalid) {
        std::cerr << "Error: could not detect Spine version from " << options.inputPath << "\n";
        return 1;
    }
    if (referenceVersion == SpineVersion::Invalid) {
        std::cerr << "Error: could not detect Spine version from " << options.referencePath << "\n";
        return 1;
    }

    SkeletonData input;
    SkeletonData reference;
    try {
        if (!readSkeleton(options.inputPath, inputVersion, input)
            || !readSkeleton(options.referencePath, referenceVersion, reference)) return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: failed to read skeleton: " << error.what() << "\n";
        return 1;
    }

    return writeTimeDiffReport(options.diffPath, options.scalesPath, input, reference) ? 0 : 1;
}

int runRestore(const CliOptions& options) {
    if (!requireSkelPath(options.sourcePath) || !requireSkelPath(options.targetPath)
        || !requireSkelPath(options.outputPath)) return 1;

    const SpineVersion sourceVersion = detectVersion(options.sourcePath);
    const SpineVersion targetVersion = detectVersion(options.targetPath);
    if (sourceVersion == SpineVersion::Invalid || targetVersion == SpineVersion::Invalid) {
        std::cerr << "Error: could not detect Spine version from source or target skeleton\n";
        return 1;
    }
    if (sourceVersion != targetVersion) {
        std::cerr << "Error: source and target skeletons must use the same Spine version\n";
        return 1;
    }

    std::vector<std::string> names;
    if (!loadNames(options.namesPath, names)) return 1;
    SkeletonData source;
    SkeletonData target;
    try {
        if (!readSkeleton(options.sourcePath, sourceVersion, source)
            || !readSkeleton(options.targetPath, targetVersion, target)) return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: failed to read skeleton: " << error.what() << "\n";
        return 1;
    }
    if (!applyRestore(target, source, names)) return 1;
    try {
        if (!writeSkeleton(options.outputPath, targetVersion, target)) return 1;
    } catch (const std::exception& error) {
        std::cerr << "Error: failed to write skeleton: " << error.what() << "\n";
        return 1;
    }
    std::cout << "restore completed for Spine " << versionName(targetVersion)
              << ": " << names.size() << " animations restored\n";
    return 0;
}

int runModify(const CliOptions& options) {
    std::string operationPath;
    if (options.command == Command::Create || options.command == Command::Delete
        || options.command == Command::Freeze) {
        operationPath = options.namesPath;
    } else if (options.command == Command::Rename || options.command == Command::Swap
               || options.command == Command::Copy || options.command == Command::Replace
               || options.command == Command::Map) {
        operationPath = options.pairsPath;
    } else if (options.command == Command::Scale) {
        operationPath = options.scalesPath;
    }

    return modify(commandName(options.command), options.inputPath, options.outputPath,
                  operationPath);
}

int runCommand(const CliOptions& options) {
    if (options.command == Command::List || options.command == Command::Search)
        return runListOrSearch(options);
    if (options.command == Command::TimeDiff) return runTimeDiff(options);
    if (options.command == Command::Restore) return runRestore(options);
    return runModify(options);
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 2;
    }

    const std::string firstArgument = argv[1];
    if (firstArgument == "--help" || firstArgument == "-h") {
        printUsage(argv[0]);
        return 0;
    }

    const Command command = parseCommand(firstArgument);
    if (command == Command::Invalid) {
        std::cerr << "Error: unknown command '" << firstArgument << "'\n";
        printUsage(argv[0]);
        return 2;
    }

    for (int index = 2; index < argc; ++index) {
        if (std::string(argv[index]) == "--help" || std::string(argv[index]) == "-h") {
            printCommandUsage(argv[0], command);
            return 0;
        }
    }

    CliOptions options;
    options.command = command;
    std::string error;
    if (!parseCommandLine(argc, argv, options, error)
        || !validateCommand(options, error)) {
        std::cerr << "Error: " << error << "\n";
        printCommandUsage(argv[0], command);
        return 2;
    }

    return runCommand(options);
}
