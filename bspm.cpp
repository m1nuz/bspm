#define _CRT_SECURE_NO_WARNINGS

#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <format>
#include <future>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <mutex>
#include <print>
#include <regex>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

#if defined(_WIN32) || defined(_WIN64)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

enum class Target { Bin, Lib, Shared, HeaderOnly };
enum class Compiler { GCC, Clang, MSVC };
enum class ModuleUnitKind { None, PrimaryInterface, Implementation, PartitionInterface, InternalPartition };
enum class PackageResolutionMode { Inspect, UseLock, UpdateAll, UpdatePackage, ReconcileLock };

constexpr char VersionTag[] = "version";
constexpr char HelpTag[] = "help";
constexpr char BuildTag[] = "build";
constexpr char RunTag[] = "run";
constexpr char TestTag[] = "test";
constexpr char CleanTag[] = "clean";
constexpr char InitTag[] = "init";
constexpr char DoctorTag[] = "doctor";
constexpr char GraphTag[] = "graph";
constexpr char CompileCommandsTag[] = "compile-commands";
constexpr char InstallTag[] = "install";
constexpr char PublishTag[] = "publish";
constexpr char ResolveTag[] = "resolve";
constexpr char LockTag[] = "lock";
constexpr std::string_view OfflineOptTag { "--offline" };
constexpr std::string_view LockedOptTag { "--locked" };
constexpr char UpdateTag[] = "update";
constexpr char AddTag[] = "add";
constexpr char RemoveTag[] = "remove";
constexpr char SearchTag[] = "search";
constexpr char InfoTag[] = "info";
constexpr char OutdatedTag[] = "outdated";
constexpr char PackageTag[] = "package";
constexpr char RegistryTag[] = "registry";
constexpr char ValidateTag[] = "validate";

constexpr char GPPCompilerTag[] = "g++";
constexpr char GCCCompilerTag[] = "gcc";
constexpr char ClangCompilerTag[] = "clang";
constexpr char ClangPPCompilerTag[] = "clang++";
constexpr char MSVCCompilerTag[] = "msvc";
constexpr char CLCompilerTag[] = "cl";
constexpr char CLExeCompilerTag[] = "cl.exe";

constexpr char StdModuleName[] = "std";
constexpr char StdCompatModuleName[] = "std.compat";

std::string_view commands[] {
    HelpTag,
    InitTag,
    BuildTag,
    DoctorTag,
    InstallTag,
    PublishTag,
    ResolveTag,
    LockTag,
    UpdateTag,
    AddTag,
    RemoveTag,
    SearchTag,
    InfoTag,
    OutdatedTag,
    PackageTag,
    RegistryTag,
    GraphTag,
    CompileCommandsTag,
    RunTag,
    TestTag,
    CleanTag,
    VersionTag,
};

constexpr std::string_view VerboseOptTag { "-v" };
constexpr std::string_view BinaryOptTag { "--bin" };
constexpr std::string_view LibraryOptTag { "--lib" };
constexpr std::string_view SharedOptTag { "--shared" };
constexpr std::string_view HeaderOnlyOptTag { "--header-only" };
constexpr std::string_view TestOptTag { "--test" };
constexpr std::string_view CompilerOptTag { "-c" };
constexpr std::string_view OutputOptTag { "-o" };
constexpr std::string_view LongOutputOptTag { "--output" };
constexpr std::string_view DebugOptTag { "--debug" };
constexpr std::string_view ReleaseOptTag { "--release" };
constexpr std::string_view DryRunOptTag { "--dry-run" };
constexpr std::string_view ExplainOptTag { "--explain" };
constexpr std::string_view DependsOptTag { "--depends" };
constexpr std::string_view ProjectOptTag { "--project" };
constexpr std::string_view JobsOptTag { "-j" };
constexpr std::string_view LongJobsOptTag { "--jobs" };
constexpr std::string_view CompileFlagOptTag { "--compile-flag" };
constexpr std::string_view LinkFlagOptTag { "--link-flag" };
constexpr std::string_view PublicCompileFlagOptTag { "--public-compile-flag" };
constexpr std::string_view PublicLinkFlagOptTag { "--public-link-flag" };
constexpr std::string_view PublicLinkLibOptTag { "--public-link-lib" };
constexpr std::string_view PlatformDefineOptTag { "--platform-define" };
constexpr std::string_view CxxFlagOptTag { "--cxxflag" };
constexpr std::string_view LdFlagOptTag { "--ldflag" };
constexpr std::string_view DefineOptTag { "--define" };
constexpr std::string_view IncludeOptTag { "--include" };
constexpr std::string_view PublicIncludeOptTag { "--public-include" };
constexpr std::string_view SourceOptTag { "--source" };
constexpr std::string_view ExcludeOptTag { "--exclude" };
constexpr std::string_view ChangeDirectoryOptTag { "-C" };
constexpr std::string_view DefaultRegistryUrl { "https://github.com/m1nuz/bspm-registry.git" };
constexpr std::string_view RetiredDepsFileName { "bspm.deps" };
constexpr std::string_view LockFileName { "bspm.lock" };
constexpr std::string_view ManifestFileName { "bspm.manifest" };
constexpr std::string_view LegacyDependenciesFileName { ".dependencies" };

std::array BuildOpts {
    BinaryOptTag,
    LibraryOptTag,
    SharedOptTag,
    VerboseOptTag,
    CompilerOptTag,
    OutputOptTag,
    LongOutputOptTag,
    DebugOptTag,
    ReleaseOptTag,
    DryRunOptTag,
    ExplainOptTag,
    ProjectOptTag,
    JobsOptTag,
    LongJobsOptTag,
    CxxFlagOptTag,
    CompileFlagOptTag,
    LinkFlagOptTag,
    PublicCompileFlagOptTag,
    PublicLinkFlagOptTag,
    LdFlagOptTag,
    DefineOptTag,
    IncludeOptTag,
    PublicIncludeOptTag,
    SourceOptTag,
    ExcludeOptTag,
};

std::array InitOpts {
    VerboseOptTag,
    ProjectOptTag,
};

constexpr char DefaultMain[] = R"(#include <iostream>

int main() {
    std::cout << "Hello, world!\n";
    return 0;
}
)";

struct CompileUnit {
    std::string file_name;
    fs::path file_path;
    fs::path relative_path;
    std::unordered_set<std::string> imports;
    std::unordered_set<std::string> std_module_imports;
    std::unordered_set<std::string> module_imports;
    std::string module_name;
    ModuleUnitKind module_kind { ModuleUnitKind::None };

    auto is_c_source() const -> bool {
        return file_path.extension() == ".c";
    }

    auto get_dependencies() const -> std::unordered_set<std::string> {
        std::unordered_set<std::string> all_deps = imports;
        all_deps.insert(module_imports.begin(), module_imports.end());
        return all_deps;
    }

    auto declares_module() const -> bool {
        return module_kind != ModuleUnitKind::None;
    }

    auto is_importable_module_unit() const -> bool {
        return module_kind == ModuleUnitKind::PrimaryInterface || module_kind == ModuleUnitKind::PartitionInterface
            || module_kind == ModuleUnitKind::InternalPartition;
    }

    auto is_primary_implementation_unit() const -> bool {
        return module_kind == ModuleUnitKind::Implementation;
    }
};

struct ModuleDeclaration {
    std::string name;
    ModuleUnitKind kind { ModuleUnitKind::None };
};

struct BuildState {
    fs::path path;
    std::unordered_map<std::string, std::string> signatures;
    bool dirty { false };
};

struct ScopedCurrentPath {
    fs::path previous_path;

    explicit ScopedCurrentPath(const fs::path& path)
        : previous_path(fs::current_path()) {
        fs::current_path(path);
    }

    ~ScopedCurrentPath() {
        std::error_code ec;
        fs::current_path(previous_path, ec);
    }
};

struct PublicFlags {
    std::vector<std::string> compile;
    std::vector<std::string> link;
    std::vector<std::string> libraries;
};

struct Context {
    PublicFlags public_flags;

    static constexpr std::string_view version { "0.2.0" };
    static constexpr std::string_view name { "bspm" };

    using Value = std::variant<uint64_t, double, std::string_view>;
    using Options = std::unordered_map<std::string_view, Value>;

    Compiler compiler { Compiler::GCC };
    std::string cc { "gcc" };
    std::string cpp_c { "g++" };
    std::string cpp_standard { "-std=c++23" };
    std::string c_flags;
    std::string cpp_flags;
    std::string ld_flags { "-lstdc++exp" };
    std::string object_extension { ".o" };
    std::string output_name;
    fs::path source_dir;
    fs::path build_dir;
    std::string target_subdir;
    fs::path package_output;
    fs::path msvc_dev_cmd;
    std::vector<std::string> user_cxx_flags;
    std::vector<std::string> user_ld_flags;
    std::vector<std::string> defines;
    std::vector<fs::path> include_dirs;
    std::vector<fs::path> public_include_dirs;
    std::vector<fs::path> dependency_public_include_dirs;
    std::vector<fs::path> source_filters;
    std::vector<fs::path> exclude_filters;

    std::vector<std::string> import_sys_headers;
    std::vector<std::string> import_std_modules;
    std::vector<std::string> dependency_import_sys_headers;
    std::vector<std::string> dependency_import_std_modules;
    std::unordered_map<std::string, fs::path> gcc_header_unit_outputs;
    std::unordered_map<std::string, fs::path> dependency_module_artifacts;
    std::vector<fs::path> dependency_link_inputs;
    std::vector<fs::path> dependency_runtime_inputs;
    bool process_sys_imports { true };

    std::vector<CompileUnit> compile_units;

    Target target { Target::Bin };
    bool target_configured { false };
    bool test { false };

    bool verbose { false };
    bool debug { true };
    bool dry_run { false };
    bool explain { false };
    bool output_name_configured { false };
    bool project_init { false };
    std::size_t jobs { 1 };
    BuildState build_state;
    std::mutex build_state_mutex;
    std::mutex output_mutex;
};

struct TargetConfig {
    bool package { false };
    bool test { false };
    std::string name;
    fs::path path;
    std::vector<std::string> common_build_options;
    std::vector<std::string> build_options;
    std::vector<std::string> dependencies;
};

struct PackageOptions {
    bool locked { false };
    bool offline { false };
    bool prebuild { false };
    fs::path registry;
    fs::path mirrors;
    std::vector<std::string_view> profile;
};

struct ProjectConfig {
    fs::path package_cache;
    std::string name;
    std::string default_target;
    fs::path root;
    bool implicit_single_target { false };
    std::vector<std::string> common_build_options;
    std::vector<TargetConfig> targets;
};

struct BuiltTargetArtifacts {
    PublicFlags public_flags;
    bool dry_run { false };
    Compiler compiler { Compiler::GCC };
    bool debug { true };
    Target target { Target::Bin };
    fs::path output_path;
    std::unordered_map<std::string, fs::path> module_artifacts;
    std::vector<std::string> import_sys_headers;
    std::vector<std::string> import_std_modules;
    std::vector<fs::path> public_include_dirs;
};

struct PackageRequirement {
    std::string name;
    std::string version;
    bool implicit_target { false };
};

struct DependenciesConfig {
    std::string name;
    std::string version;
    std::string registry;
    std::vector<PackageRequirement> requirements;
};

struct PackageMetadata {
    std::string name;
    std::string version;
    std::size_t package_revision { 0 };
    std::string source_kind;
    std::string source;
    std::string source_revision;
    std::string build_location;
    fs::path build_manifest;
    std::string default_target;
    std::vector<std::string> export_targets;
    std::vector<PackageRequirement> requirements;
};

struct PackageTargetInterface {
    std::string default_target;
    std::unordered_set<std::string> targets;
    std::unordered_set<std::string> exported_targets;
};

using PackageTargetInterfaces = std::unordered_map<std::string, PackageTargetInterface>;

struct LockedPackage {
    std::string reference;
    std::string source_revision;
};

enum class LockLayout { GitV1, SnapshotV1, SnapshotV2, AnonymousV2, Current };
using LockEntries = std::vector<std::vector<std::string>>;

struct LockConfig {
    LockLayout layout { LockLayout::Current };

    auto requires_manifest_migration() const -> bool {
        return layout != LockLayout::Current && layout != LockLayout::GitV1;
    }

    std::string original;
    LockEntries entries;
    bool present { false };
    std::string registry_source;
    std::string registry_revision;
    std::unordered_map<std::string, LockedPackage> packages;
};

struct CompileCommandEntry {
    fs::path directory;
    std::string command;
    fs::path file;
    fs::path output;
};

struct SourceCompilePlan {
    std::string_view compiler;
    std::vector<std::string> args;
    fs::path output;
    fs::path depfile;
};

auto configure_target_paths(Context& context, const fs::path& source_dir) -> void;
auto build_option_views(const std::vector<std::string>& options) -> std::vector<std::string_view>;
auto init_gcc_compiler(Context& context) -> void;
auto init_clang_compiler(Context& context) -> void;
auto init_msvc_compiler(Context& context) -> void;
auto is_option_argument(std::string_view argument) -> bool;

auto quote_arg(std::string_view arg) -> std::string {
    const bool needs_quotes = arg.find_first_of(" \t\"") != std::string_view::npos;
    if (!needs_quotes) {
        return std::string { arg };
    }

    std::string quoted;
    quoted.reserve(arg.size() + 2);
    quoted.push_back('"');
    for (char ch : arg) {
        if (ch == '"') {
            quoted.push_back('\\');
        }
        quoted.push_back(ch);
    }
    quoted.push_back('"');
    return quoted;
}

auto path_arg(const fs::path& path) -> std::string {
    return quote_arg(path.generic_string());
}

struct ProcessInvocation {
    std::string executable;
    std::vector<std::string> args;
    std::string display_command;
};

auto find_file_recursively(const fs::path& root, std::string_view filename) -> fs::path {
    std::error_code ec;
    if (!fs::exists(root, ec)) {
        return {};
    }

    fs::path candidate;
    fs::recursive_directory_iterator it { root, fs::directory_options::skip_permission_denied, ec };
    fs::recursive_directory_iterator end;
    while (!ec && it != end) {
        if (it->is_regular_file(ec) && it->path().filename() == filename) {
            candidate = it->path();
        }
        it.increment(ec);
    }

    return candidate;
}

auto find_vs_dev_cmd() -> fs::path {
    if (const char* vs_install_dir = std::getenv("VSINSTALLDIR"); vs_install_dir && *vs_install_dir) {
        fs::path dev_cmd = fs::path { vs_install_dir } / "Common7" / "Tools" / "VsDevCmd.bat";
        std::error_code ec;
        if (fs::exists(dev_cmd, ec)) {
            return dev_cmd;
        }
    }

#if defined(_WIN32) || defined(_WIN64)
    for (const char* env_root : { "ProgramFiles", "ProgramFiles(x86)" }) {
        if (const char* root = std::getenv(env_root); root && *root) {
            fs::path dev_cmd = find_file_recursively(fs::path { root } / "Microsoft Visual Studio", "VsDevCmd.bat");
            if (!dev_cmd.empty()) {
                return dev_cmd;
            }
        }
    }

    for (const fs::path& root : {
             fs::path { "C:/Program Files/Microsoft Visual Studio" },
             fs::path { "C:/Program Files (x86)/Microsoft Visual Studio" },
         }) {
        fs::path dev_cmd = find_file_recursively(root, "VsDevCmd.bat");
        if (!dev_cmd.empty()) {
            return dev_cmd;
        }
    }
#endif

    return {};
}

auto environment_path_entries() -> std::vector<fs::path> {
    std::vector<fs::path> entries;
    const char* raw_path = std::getenv("PATH");
    if (!raw_path || !*raw_path) {
        return entries;
    }

    std::string_view path { raw_path };
#if defined(_WIN32) || defined(_WIN64)
    constexpr char separator = ';';
#else
    constexpr char separator = ':';
#endif

    std::size_t start = 0;
    while (start <= path.size()) {
        const auto end = path.find(separator, start);
        const auto part = path.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (!part.empty()) {
            entries.emplace_back(part);
        }
        if (end == std::string_view::npos) {
            break;
        }
        start = end + 1;
    }

    return entries;
}

auto executable_candidates(std::string_view executable) -> std::vector<fs::path> {
    fs::path requested { executable };
#if defined(_WIN32) || defined(_WIN64)
    if (!requested.extension().empty()) {
        return { requested };
    }

    std::vector<fs::path> candidates;
    if (const char* raw_extensions = std::getenv("PATHEXT"); raw_extensions && *raw_extensions) {
        std::string_view extensions { raw_extensions };
        std::size_t start = 0;
        while (start <= extensions.size()) {
            const auto end = extensions.find(';', start);
            const auto part
                = extensions.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
            if (!part.empty()) {
                candidates.emplace_back(std::string { executable } + std::string { part });
            }
            if (end == std::string_view::npos) {
                break;
            }
            start = end + 1;
        }
    }

    candidates.push_back(requested);
    candidates.emplace_back(std::string { executable } + ".exe");
    return candidates;
#else
    return { requested };
#endif
}

auto find_executable_on_path(std::string_view executable) -> fs::path {
    const fs::path requested { executable };
    std::error_code ec;
    if (requested.has_parent_path() && fs::exists(requested, ec)) {
        return requested;
    }

    for (const auto& directory : environment_path_entries()) {
        for (const auto& candidate_name : executable_candidates(executable)) {
            auto candidate = directory / candidate_name;
            if (fs::is_regular_file(candidate, ec)) {
#if !defined(_WIN32) && !defined(_WIN64)
                if (access(candidate.c_str(), X_OK) != 0) {
                    continue;
                }
#endif
                return candidate;
            }
        }
    }

    return {};
}

auto compiler_label(Compiler compiler) -> std::string_view {
    switch (compiler) {
    case Compiler::GCC:
        return "gcc";
    case Compiler::Clang:
        return "clang";
    case Compiler::MSVC:
        return "msvc";
    }

    return "unknown";
}

auto select_compiler(Context& context, std::string_view compiler, std::string_view source) -> bool {
    if (compiler == GPPCompilerTag || compiler == GCCCompilerTag) {
        init_gcc_compiler(context);
        return true;
    }
    if (compiler == ClangPPCompilerTag || compiler == ClangCompilerTag) {
        init_clang_compiler(context);
        return true;
    }
    if (compiler == MSVCCompilerTag || compiler == CLCompilerTag || compiler == CLExeCompilerTag) {
        init_msvc_compiler(context);
        return true;
    }

    std::println("Error: Unknown compiler parameter {} in {}", compiler, source);
    return false;
}

auto print_doctor_check(std::string_view status, std::string_view label, std::string_view detail = {}) -> void {
    if (detail.empty()) {
        std::println("[{}] {}", status, label);
    } else {
        std::println("[{}] {}: {}", status, label, detail);
    }
}

auto missing_tool_message(std::string_view tool) -> std::string {
    std::string_view hint = "Install the tool and add its directory to PATH.";
    if (tool == "g++" || tool == "gcc") {
        hint = "Install GCC with C++ support and add its bin directory to PATH.";
    } else if (tool == "clang++") {
        hint = "Install Clang and add the LLVM bin directory to PATH.";
    } else if (tool == "ar") {
        hint = "Install an archiver such as GNU binutils and make ar available on PATH for static libraries.";
    } else if (tool == "cl" || tool == "cl.exe" || tool == "lib" || tool == "lib.exe") {
        hint = "Install the Visual Studio C++ build tools and use a Developer Command Prompt.";
    } else if (tool == "git") {
        hint = "Install Git to fetch packages.";
    }
    return std::format("{} was not found on PATH. {}", tool, hint);
}

auto doctor_compiler_details(Context& context) -> bool;

auto doctor_command(Context& context) -> bool {
    std::println("{} doctor", context.name);
    std::println("profile: {}", compiler_label(context.compiler));

    bool ok = true;
    auto check_tool = [&](std::string_view label, std::string_view executable, bool required = true) {
        auto path = find_executable_on_path(executable);
        if (path.empty()) {
            print_doctor_check(required ? "fail" : "warn", label, missing_tool_message(executable));
            ok = ok && !required;
            return;
        }

        print_doctor_check("ok", label, path.string());
    };

    if (context.compiler == Compiler::GCC) {
        check_tool("C++ compiler", context.cpp_c);
        check_tool("C compiler", context.cc);
        check_tool("static library archiver", "ar");
        print_doctor_check("note", "modules", "GCC targets using modules or header units need -fmodules");
        if (context.ld_flags.find("-lstdc++exp") != std::string::npos) {
            print_doctor_check("note", "standard library", "import std may need libstdc++exp");
        }
    } else if (context.compiler == Compiler::Clang) {
        check_tool("C++ compiler", context.cpp_c);
        check_tool("C compiler", context.cc);
        check_tool("static library archiver", "ar");
        print_doctor_check("note", "modules", "BSPM passes named module dependencies to Clang with -fmodule-file");
    } else {
        const auto cl_path = find_executable_on_path("cl.exe");
        if (!cl_path.empty()) {
            print_doctor_check("ok", "C++ compiler", cl_path.string());
        } else if (!context.msvc_dev_cmd.empty()) {
            print_doctor_check("ok", "C++ compiler", "cl.exe will be loaded through VsDevCmd.bat");
        } else {
            print_doctor_check("fail", "C++ compiler", missing_tool_message("cl.exe"));
            ok = false;
        }

        const auto lib_path = find_executable_on_path("lib.exe");
        if (!lib_path.empty()) {
            print_doctor_check("ok", "static library archiver", lib_path.string());
        } else if (!context.msvc_dev_cmd.empty()) {
            print_doctor_check("ok", "static library archiver", "lib.exe will be loaded through VsDevCmd.bat");
        } else {
            print_doctor_check("fail", "static library archiver", missing_tool_message("lib.exe"));
            ok = false;
        }

        if (!context.msvc_dev_cmd.empty()) {
            print_doctor_check("ok", "Visual Studio developer environment", context.msvc_dev_cmd.string());
        } else if (std::getenv("VSCMD_VER") && !cl_path.empty()) {
            print_doctor_check("ok", "Visual Studio developer environment", "already active");
        } else {
            print_doctor_check("warn", "Visual Studio developer environment", "VsDevCmd.bat was not found");
        }
        print_doctor_check("note", "modules", "BSPM passes named module dependencies to MSVC with /reference");
    }

    if (context.verbose && (!context.msvc_dev_cmd.empty() || !find_executable_on_path(context.cpp_c).empty())) {
        if (!doctor_compiler_details(context)) {
            ok = false;
        }
    }
    check_tool("package source client", "git", false);
    print_doctor_check("note", "build directory", "generated files are written under <target>/build/<profile>");
    return ok;
}

auto init_doctor_context(Context& context, int argc, char* argv[], int32_t index) -> bool {
    for (int32_t idx = index; idx < argc; ++idx) {
        std::string_view opt { argv[idx] };

        if (opt == VerboseOptTag) {
            context.verbose = true;
            continue;
        }

        if (opt != CompilerOptTag) {
            std::println("Error: Invalid option '{}' for {} command", opt, DoctorTag);
            return false;
        }

        if (idx + 1 >= argc || is_option_argument(argv[idx + 1])) {
            std::println("Error: Invalid option '{}' for {} command, option didn't have parameter", opt, DoctorTag);
            return false;
        }

        if (!select_compiler(context, argv[++idx], "doctor command")) {
            return false;
        }
    }

    return true;
}

auto wrap_msvc_command(const Context& context, std::string_view command) -> std::string {
    if (context.compiler != Compiler::MSVC || context.msvc_dev_cmd.empty()) {
        return std::string { command };
    }

    std::string wrapped { "call " };
    wrapped += path_arg(context.msvc_dev_cmd);
    wrapped += " -arch=x64 -host_arch=x64 >nul && ";
    wrapped += command;
    return wrapped;
}

auto split_argument_tokens(std::string_view value, std::vector<std::string>& tokens) -> bool {
    std::string token;
    bool in_quotes = false;
    bool escaped = false;

    auto flush_token = [&] {
        if (!token.empty()) {
            tokens.push_back(std::move(token));
            token.clear();
        }
    };

    for (char ch : value) {
        if (escaped) {
            token.push_back(ch);
            escaped = false;
            continue;
        }

        if (in_quotes && ch == '\\') {
            escaped = true;
            continue;
        }

        if (ch == '"') {
            in_quotes = !in_quotes;
            continue;
        }

        if (!in_quotes && std::isspace(static_cast<unsigned char>(ch))) {
            flush_token();
            continue;
        }

        token.push_back(ch);
    }

    if (escaped || in_quotes) {
        return false;
    }

    flush_token();
    return true;
}

auto normalize_process_args(std::span<const std::string> args, std::vector<std::string>& normalized) -> bool {
    for (const auto& arg : args) {
        if (!split_argument_tokens(arg, normalized)) {
            std::println("Error: invalid quoted command argument '{}'", arg);
            return false;
        }
    }
    return true;
}

auto render_command(std::string_view command, std::span<const std::string> args) -> std::string {
    std::string rendered { quote_arg(command) };
    for (const auto& arg : args) {
        rendered += " ";
        rendered += quote_arg(arg);
    }
    return rendered;
}

auto make_process_invocation(
    const Context& context, std::string_view command, std::span<const std::string> args) -> ProcessInvocation {
    ProcessInvocation invocation;
    invocation.executable = command;
    if (!normalize_process_args(args, invocation.args)) {
        return {};
    }

    invocation.display_command = render_command(command, invocation.args);
    if (context.compiler == Compiler::MSVC && !context.msvc_dev_cmd.empty()) {
        invocation.executable = "cmd.exe";
        invocation.args = { "/D", "/S", "/C", wrap_msvc_command(context, invocation.display_command) };
        invocation.display_command = invocation.args.back();
    }
    return invocation;
}

auto quote_windows_process_arg(std::string_view arg) -> std::string {
    const bool needs_quotes
        = arg.empty() || arg.find_first_of(" \t\n\v\"") != std::string_view::npos;
    if (!needs_quotes) {
        return std::string { arg };
    }

    std::string quoted;
    quoted.push_back('"');
    std::size_t backslashes = 0;

    for (char ch : arg) {
        if (ch == '\\') {
            ++backslashes;
            continue;
        }

        if (ch == '"') {
            quoted.append(backslashes * 2 + 1, '\\');
            quoted.push_back('"');
            backslashes = 0;
            continue;
        }

        quoted.append(backslashes, '\\');
        backslashes = 0;
        quoted.push_back(ch);
    }

    quoted.append(backslashes * 2, '\\');
    quoted.push_back('"');
    return quoted;
}

auto spawn_process(const std::string& executable, std::span<const std::string> args) -> int {
    std::vector<std::string> argv_storage;
    argv_storage.reserve(args.size() + 1);
    argv_storage.push_back(executable);
    argv_storage.insert(std::end(argv_storage), std::begin(args), std::end(args));

#if defined(_WIN32) || defined(_WIN64)
    std::string command_line;
    for (const auto& arg : argv_storage) {
        if (!command_line.empty()) {
            command_line.push_back(' ');
        }
        // cmd /S /C consumes one raw command string, including its inner path quotes.
        if (executable == "cmd.exe" && args.size() == 4 && args[2] == "/C" && &arg == &argv_storage.back()) {
            command_line += '"' + arg + '"';
        } else {
            command_line += quote_windows_process_arg(arg);
        }
    }

    STARTUPINFOA startup_info {};
    PROCESS_INFORMATION process_info {};
    startup_info.cb = sizeof(startup_info);

    const BOOL created = CreateProcessA(nullptr, command_line.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr,
        &startup_info, &process_info);
    if (!created) {
        return static_cast<int>(GetLastError());
    }

    WaitForSingleObject(process_info.hProcess, INFINITE);

    DWORD exit_code = 1;
    if (!GetExitCodeProcess(process_info.hProcess, &exit_code)) {
        exit_code = GetLastError();
    }

    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
    return static_cast<int>(exit_code);
#else
    std::vector<char*> argv;
    argv.reserve(argv_storage.size() + 1);
    for (auto& arg : argv_storage) {
        argv.push_back(arg.data());
    }
    argv.push_back(nullptr);

    const pid_t pid = fork();
    if (pid == -1) {
        return errno == 0 ? 1 : errno;
    }

    if (pid == 0) {
        execvp(executable.c_str(), argv.data());
        _exit(127);
    }

    int status = 0;
    if (waitpid(pid, &status, 0) == -1) {
        return errno == 0 ? 1 : errno;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return status;
#endif
}

auto execute_process_invocation(Context& context, const ProcessInvocation& invocation, std::string_view label = {}) -> bool {
    if (invocation.executable.empty()) {
        return false;
    }

    if (context.verbose) {
        std::scoped_lock lock { context.output_mutex };
        std::println("command: {}", invocation.display_command);
        std::fflush(stdout);
    }

    if (context.dry_run) {
        if (!context.verbose) {
            std::scoped_lock lock { context.output_mutex };
            std::println("command: {}", invocation.display_command);
        }
        return true;
    }

    const int status = spawn_process(invocation.executable, invocation.args);
    if (status != 0) {
        std::scoped_lock lock { context.output_mutex };
        const auto& tool = invocation.executable;
        if (!fs::path { tool }.has_parent_path() && find_executable_on_path(tool).empty()) {
            std::println("Error: {}", missing_tool_message(tool));
            return false;
        }
        const auto step = label.empty() ? std::string {} : std::format(" for '{}'", label);
        std::println("Error: {} failed{} with status {}", tool, step, status);
        if (context.compiler == Compiler::GCC
            && std::ranges::find(invocation.args, "-fmodules") != invocation.args.end()) {
            std::println("Hint: If g++ rejects -fmodules, use GCC 15 or newer. Check with 'bspm doctor -c g++ -v'.");
        }
        if (label.starts_with("header unit <")) {
            std::println("Hint: Check header-unit support in your compiler and standard library, or use #include.");
        }
        return false;
    }

    return true;
}

auto execute_command(Context& context, std::string_view command, std::span<const std::string> args) -> bool {
    const auto invocation = make_process_invocation(context, command, args);
    return execute_process_invocation(context, invocation);
}

auto encode_state_field(std::string_view value) -> std::string {
    std::string encoded;
    encoded.reserve(value.size());
    for (char ch : value) {
        if (ch == '\\') {
            encoded += "\\\\";
        } else if (ch == '\t') {
            encoded += "\\t";
        } else if (ch == '\n') {
            encoded += "\\n";
        } else if (ch == '\r') {
            encoded += "\\r";
        } else {
            encoded.push_back(ch);
        }
    }
    return encoded;
}

auto decode_state_field(std::string_view value, bool& ok) -> std::string {
    std::string decoded;
    decoded.reserve(value.size());
    for (std::size_t index = 0; index < value.size(); ++index) {
        const char ch = value[index];
        if (ch != '\\') {
            decoded.push_back(ch);
            continue;
        }

        if (index + 1 >= value.size()) {
            ok = false;
            return {};
        }

        const char escaped = value[++index];
        if (escaped == '\\') {
            decoded.push_back('\\');
        } else if (escaped == 't') {
            decoded.push_back('\t');
        } else if (escaped == 'n') {
            decoded.push_back('\n');
        } else if (escaped == 'r') {
            decoded.push_back('\r');
        } else {
            ok = false;
            return {};
        }
    }
    return decoded;
}

auto state_key_for_path(const fs::path& path) -> std::string {
    return path.lexically_normal().generic_string();
}

auto load_build_state(Context& context) -> bool {
    context.build_state.path = context.build_dir / ".bspm-state";
    context.build_state.signatures.clear();
    context.build_state.dirty = false;

    std::ifstream file { context.build_state.path };
    if (!file) {
        return true;
    }

    std::string line;
    if (!std::getline(file, line) || line != "bspm-state-v2") {
        return true;
    }

    while (std::getline(file, line)) {
        const auto separator = line.find('\t');
        if (separator == std::string::npos) {
            continue;
        }

        bool ok = true;
        auto key = decode_state_field(std::string_view { line }.substr(0, separator), ok);
        if (!ok) {
            continue;
        }

        auto signature = decode_state_field(std::string_view { line }.substr(separator + 1), ok);
        if (!ok) {
            continue;
        }

        context.build_state.signatures[std::move(key)] = std::move(signature);
    }

    return true;
}

auto write_text_file_atomically(const fs::path& path, std::string_view contents, std::string_view description) -> bool;
auto install_temporary_file(const fs::path& temporary_path, const fs::path& path, std::string_view description) -> bool;

auto save_build_state(Context& context) -> bool {
    if (context.dry_run || !context.build_state.dirty) {
        return true;
    }

    std::ostringstream file;
    std::vector<std::string> keys;
    keys.reserve(context.build_state.signatures.size());
    for (const auto& [key, _] : context.build_state.signatures) {
        keys.push_back(key);
    }
    std::sort(std::begin(keys), std::end(keys));

    file << "bspm-state-v2\n";
    for (const auto& key : keys) {
        file << encode_state_field(key) << '\t' << encode_state_field(context.build_state.signatures[key]) << '\n';
    }

    return write_text_file_atomically(context.build_state.path, file.str(), "build state");
}

auto tokenize_depfile_dependencies(std::string_view dependencies) -> std::vector<std::string> {
    std::vector<std::string> tokens;
    std::string token;
    bool escaped = false;

    auto flush_token = [&] {
        if (!token.empty()) {
            tokens.push_back(std::move(token));
            token.clear();
        }
    };

    for (char ch : dependencies) {
        if (escaped) {
            // Clang on Windows uses literal backslashes as well as Make escapes.
            if (!std::isspace(static_cast<unsigned char>(ch)) && ch != '\\' && ch != '#') {
                token.push_back('\\');
            }
            if (ch != '\r' && ch != '\n') {
                token.push_back(ch);
            }
            escaped = false;
            continue;
        }

        if (ch == '\\') {
            escaped = true;
            continue;
        }

        if (std::isspace(static_cast<unsigned char>(ch))) {
            flush_token();
            continue;
        }

        token.push_back(ch);
    }

    if (escaped) {
        token.push_back('\\');
    }
    flush_token();
    return tokens;
}

// MSVC /sourceDependencies emits a UTF-8 JSON report per translation unit.
auto append_msvc_includes(const std::string& contents, std::vector<fs::path>& inputs) -> bool {
    constexpr std::string_view field_name = R"("Includes")";
    const auto field = contents.find(field_name);
    if (field == std::string::npos) {
        return false;
    }
    std::istringstream stream { contents.substr(field + field_name.size()) };
    char ch;
    if (!(stream >> ch) || ch != ':' || !(stream >> ch) || ch != '[') {
        return false;
    }
    stream >> std::ws;
    if (stream.peek() == ']') {
        return true;
    }
    for (;;) {
        std::string path;
        if (stream.peek() != '"' || !(stream >> std::quoted(path)) || path.empty() || !(stream >> ch)) {
            return false;
        }
        inputs.emplace_back(std::u8string(path.begin(), path.end()));
        if (ch == ']') {
            return true;
        }
        if (ch != ',') {
            return false;
        }
        stream >> std::ws;
    }
}

auto append_depfile_dependencies(const Context& context, const fs::path& depfile,
    std::span<const fs::path> outputs, std::vector<fs::path>& inputs) -> bool {
    std::ifstream file { depfile };
    if (!file) {
        return false;
    }

    std::string contents { std::istreambuf_iterator<char> { file }, std::istreambuf_iterator<char> {} };
    if (context.compiler == Compiler::MSVC) {
        return append_msvc_includes(contents, inputs);
    }
    std::string normalized;
    normalized.reserve(contents.size());
    for (std::size_t index = 0; index < contents.size(); ++index) {
        const char ch = contents[index];
        if (ch == '\\' && index + 1 < contents.size()
            && (contents[index + 1] == '\n'
                || (contents[index + 1] == '\r' && index + 2 < contents.size() && contents[index + 2] == '\n'))) {
            normalized.push_back(' ');
            if (contents[index + 1] == '\r') {
                index += 2;
            } else {
                ++index;
            }
            continue;
        }

        normalized.push_back(ch);
    }

    // Skip a possible drive letter in the output path.
    const bool drive = normalized.size() > 2 && normalized[1] == ':' && (normalized[2] == '/' || normalized[2] == '\\');
    const auto separator = normalized.find(':', drive ? 2 : 0);
    if (separator == std::string::npos) {
        return false;
    }

    const auto dependency_start = separator + 1;
    const auto dependency_end = normalized.find('\n', dependency_start);
    const auto dependency_count
        = dependency_end == std::string::npos ? std::string_view::npos : dependency_end - dependency_start;

    // Generated headers can live beside the objects. Exclude only this step's own outputs.
    std::vector<fs::path> output_paths;
    output_paths.reserve(outputs.size());
    for (const auto& output : outputs) {
        output_paths.push_back((context.build_dir / output).lexically_normal());
    }

    const auto initial_size = inputs.size();
    for (const auto& token : tokenize_depfile_dependencies(
             std::string_view { normalized }.substr(dependency_start, dependency_count))) {
        fs::path path { token };
        if (path.empty()) {
            continue;
        }
        auto dependency = context.build_dir / path;
        if (std::ranges::find(output_paths, dependency.lexically_normal()) == output_paths.end()) {
            inputs.push_back(std::move(dependency));
        }
    }

    return inputs.size() > initial_size;
}

auto compile_depfile_path(const fs::path& unit_object_path) -> fs::path {
    return fs::path { unit_object_path.string() + ".d" };
}

auto append_non_msvc_depfile_args(std::vector<std::string>& args, const fs::path& depfile) -> void {
    args.push_back(std::string { "-MMD" });
    args.push_back(std::string { "-MP" });
    args.push_back(std::string { "-MF" });
    args.push_back(path_arg(depfile));
}

struct Fingerprint {
    std::uint64_t value { 14695981039346656037ULL };

    void add(std::string_view text) {
        for (unsigned char byte : text) {
            value = (value ^ byte) * 1099511628211ULL;
        }
        value *= 1099511628211ULL;
    }

    auto key() const -> std::string { return std::format("{:016x}", value); }
};

auto fingerprint_file_metadata(Fingerprint& fingerprint, const fs::path& path) -> bool {
    fingerprint.add(path.lexically_normal().generic_string());
#if defined(_WIN32)
    // Some MinGW versions truncate last_write_time to whole seconds.
    WIN32_FILE_ATTRIBUTE_DATA info {};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &info)
        || (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        return false;
    }
    fingerprint.add(std::to_string(info.ftLastWriteTime.dwHighDateTime));
    fingerprint.add(std::to_string(info.ftLastWriteTime.dwLowDateTime));
    fingerprint.add(std::to_string(info.nFileSizeHigh));
    fingerprint.add(std::to_string(info.nFileSizeLow));
#else
    std::error_code ec;
    const auto time = fs::last_write_time(path, ec);
    if (ec) {
        return false;
    }
    const auto size = fs::file_size(path, ec);
    if (ec) {
        return false;
    }
    fingerprint.add(std::to_string(time.time_since_epoch().count()));
    fingerprint.add(std::to_string(size));
#endif
    return true;
}

auto build_step_signature(
    const std::string& command, std::span<const fs::path> outputs, std::span<const fs::path> inputs) -> std::string {
    Fingerprint fingerprint;
    fingerprint.add(command);
    fingerprint.add(std::to_string(outputs.size()));
    for (const auto& output : outputs) {
        if (!fingerprint_file_metadata(fingerprint, output)) {
            return {};
        }
    }
    for (const auto& input : inputs) {
        if (!fingerprint_file_metadata(fingerprint, input)) {
            return {};
        }
    }
    return fingerprint.key();
}

auto step_is_up_to_date(Context& context, std::span<const fs::path> outputs, const std::string& signature) -> bool {
    if (outputs.empty() || signature.empty()) {
        return false;
    }
    std::scoped_lock lock { context.build_state_mutex };
    auto it = context.build_state.signatures.find(state_key_for_path(outputs.front()));
    return it != context.build_state.signatures.end() && it->second == signature;
}

// Invalidate once before a worker can replace any outputs. Only a successful
// target publishes new state, even if other workers finish after a failure.
auto begin_build_update(Context& context) -> bool {
    if (context.dry_run) {
        return true;
    }
    std::scoped_lock lock { context.build_state_mutex };
    if (!context.build_state.dirty) {
        std::error_code ec;
        fs::remove(context.build_state.path, ec);
        if (ec) {
            std::println("Error: cannot invalidate '{}': {}", context.build_state.path.string(), ec.message());
            return false;
        }
        context.build_state.dirty = true;
    }
    return true;
}

auto record_build_step(Context& context, std::span<const fs::path> outputs, const std::string& signature) -> void {
    if (outputs.empty()) {
        return;
    }

    std::scoped_lock lock { context.build_state_mutex };
    context.build_state.signatures[state_key_for_path(outputs.front())] = signature;
}

auto execute_incremental_command(Context& context, std::string_view command, std::span<const std::string> args,
    std::span<const fs::path> outputs, std::span<const fs::path> inputs, std::string_view label,
    const fs::path& depfile = {}, const fs::path& temporary = {}) -> bool {
    const auto invocation = make_process_invocation(context, command, args);
    auto signature = [&]() -> std::string {
        if (depfile.empty()) {
            return build_step_signature(invocation.display_command, outputs, inputs);
        }
        std::vector<fs::path> all_inputs(inputs.begin(), inputs.end());
        if (!append_depfile_dependencies(context, depfile, outputs, all_inputs)) {
            return {};
        }
        return build_step_signature(invocation.display_command, outputs, all_inputs);
    };

    if (!context.dry_run && step_is_up_to_date(context, outputs, signature())) {
        if (context.verbose) {
            std::scoped_lock lock { context.output_mutex };
            std::println("up to date: {}", label);
        }
        return true;
    }

    if (!begin_build_update(context)) {
        return false;
    }

    // ar updates members in place. Always start a changed archive empty so
    // removed sources disappear, and keep the last good archive on failure.
    if (!temporary.empty() && !context.dry_run) {
        std::error_code ec;
        fs::remove(temporary, ec);
        if (ec) {
            std::println("Error: cannot prepare archive '{}': {}", temporary.string(), ec.message());
            return false;
        }
    }
    if (!execute_process_invocation(context, invocation, label)) {
        if (!temporary.empty() && !context.dry_run) {
            std::error_code ec;
            fs::remove(temporary, ec);
        }
        return false;
    }
    if (!context.dry_run) {
        if (!temporary.empty() && !install_temporary_file(temporary, outputs.front(), "archive")) {
            return false;
        }
        record_build_step(context, outputs, signature());
    }

    return true;
}

auto help_command(Context& context, std::string_view command) -> void {
    if (command.empty()) {
        std::println("{} {}", context.name, context.version);
        std::println("");
        std::println("Usage:");
        std::println("\t{} <command> [dir] [options]", context.name);
        std::println("");
        std::println("Commands:");
        for (auto cmd : commands) {
            std::println("\t{}", cmd);
        }
        std::println("");
        std::println("Type '{} help <command>' for command-specific help.", context.name);

        return;
    }

    if (command == VersionTag) {
        std::println("Usage:");
        std::println("\t{} {}", context.name, VersionTag);
        std::println("");
        std::println("Show {} current version.", context.name);
        return;
    }

    if (command == InitTag) {
        std::println("Usage:");
        std::println("\t{} {} [dir] [--project]", context.name, InitTag);
        std::println("");
        std::println("Create bspm.manifest in the given or current folder. --project also adds bspm.build and an app target.");
        return;
    }

    if (command == BuildTag) {
        std::println("Usage:");
        std::println("\t{} {} [dir|target|all] [options]", context.name, BuildTag);
        std::println("");
        std::println("Options:");
        std::println("\t-c <g++|clang++|msvc>\tChoose compiler");
        std::println("\t-o, --output <name>\tSet output file name");
        std::println("\t--bin\t\t\tBuild executable target");
        std::println("\t--lib\t\t\tBuild static library target");
        std::println("\t--shared\t\tBuild shared library target");
        std::println("\t--header-only\t\tExport headers without building a library (target declarations only)");
        std::println("\t--test\t\t\tMark an executable as a test (target declarations only)");
        std::println("\t--debug\t\t\tBuild with debug flags");
        std::println("\t--release\t\tBuild with optimization flags and NDEBUG");
        std::println("\t--dry-run\t\tPrint compile/link commands without running them");
        std::println("\t--locked\t\tRequire a matching bspm.lock before restoring dependencies");
        std::println("\t--offline\t\tUse local registries and package sources only");
        std::println("\t--explain\t\tPrint discovered graph before building");
        std::println("\t--project\t\tTreat [dir] as a project root containing bspm.build");
        std::println("\t-j, --jobs <count>\tCompile independent source files in parallel");
        std::println("\t--cxxflag, --compile-flag <flag>\tAdd a private compiler flag");
        std::println("\t--ldflag, --link-flag <flag>\tAdd a private linker flag");
        std::println("\t--public-compile-flag <flag>\tCompile this target and dependents with the flag");
        std::println("\t--public-link-flag <flag>\tLink this target and dependents with the flag");
        std::println("\t--public-link-lib <windows|linux> <name>...\tExport system libraries (targets only)");
        std::println("\t--platform-define <windows|linux> <name[=value]>...\tPrivate definitions (targets only)");
        std::println("\t--depends <target>...\tDeclare local or package dependencies (targets only)");
        std::println("\t--define <name[=value]>...\tAdd preprocessor definitions");
        std::println("\t--include <dir>...\tAdd include directories");
        std::println("\t--public-include <dir>...\tAdd and export include directories");
        std::println("\t--source <path>...\tRestrict discovery to listed files or directories");
        std::println("\t--exclude <path>...\tExclude files or directories from source discovery");
        std::println("\t-v\t\t\tPrint commands while building");
        return;
    }

    if (command == DoctorTag) {
        std::println("Usage:");
        std::println("\t{} {} [-c <g++|clang++|msvc>] [-v]", context.name, DoctorTag);
        std::println("");
        std::println("Check local compiler and archive tools used by {}.", context.name);
        std::println("Use -v to print the compiler version and check standard library module sources.");
        return;
    }

    if (command == PublishTag) {
        std::println("Usage: {} publish [dir|-C dir] --registry <path> --source <https-url> --source-revision <commit>",
            context.name);
        std::println("       [--source-dir <mirrors>] [--baseline] [--dry-run]");
        std::println("Publish bspm.manifest and bspm.recipe to a new local registry version at revision zero.");
        std::println("Check the pinned commit in dir or <mirrors>/<package>. Preview with --dry-run.");
        std::println("Only --baseline changes the default pin. No Git commit or push is performed.");
        return;
    }

    if (command == LockTag) {
        std::println("Usage: {} lock [dir] [--registry <local-path>] [--check|--migrate|--update]", context.name);
        std::println("Create a format 2 lock or verify existing pins. Use -C <dir> in place of a positional directory.");
        std::println("--check requires a lock. --migrate verifies legacy pins before conversion. --update refreshes format 2.");
        return;
    }

    if (command == ResolveTag) {
        std::println("Usage: {} resolve [dir] [--registry <local-path>] [--locked]", context.name);
        std::println("--locked requires an existing, valid bspm.lock.");
        std::println("Read bspm.manifest and list dependency-first selections without fetching or writing.");
        std::println("Use -C <dir> instead of a positional directory. A local registry is required.");
        return;
    }

    if (command == InstallTag) {
        std::println("Usage: {} install [dir|-C <dir>] [--registry <path>] [--source-dir <path>] [--locked] [--offline]", context.name);
        std::println("       [--prebuild] [-c <g++|clang++|msvc>] [--debug|--release] [-v]");
        std::println("Restore packages from bspm.manifest. Use --prebuild to compile package targets.");
        std::println("--locked requires bspm.lock. --offline forbids fetching. --source-dir supplies local Git checkouts by name.");
        return;
    }

    if (command == UpdateTag) {
        std::println("Usage:");
        std::println("\t{} {} [package] [-C <project-dir>]", context.name, UpdateTag);
        std::println("");
        std::println("Refresh the registry and rewrite bspm.lock for all dependencies or one package closure.");
        return;
    }

    if (command == AddTag) {
        std::println("Usage:");
        std::println("\t{} {} <package> [constraint] [-C <project-dir>]", context.name, AddTag);
        std::println("");
        std::println("Add a direct requirement or semantic-version constraint and update its dependency closure.");
        return;
    }

    if (command == RemoveTag) {
        std::println("Usage:");
        std::println("\t{} {} <package> [-C <project-dir>]", context.name, RemoveTag);
        std::println("");
        std::println("Remove a direct requirement and prune packages no longer reachable from bspm.lock.");
        return;
    }

    if (command == SearchTag) {
        std::println("Usage:");
        std::println("\t{} {} [query] [-C <project-dir>]", context.name, SearchTag);
        std::println("");
        std::println("Search the selected registry and show baseline, latest, and locked versions.");
        return;
    }

    if (command == InfoTag) {
        std::println("Usage:");
        std::println("\t{} {} <package> [-C <project-dir>]", context.name, InfoTag);
        std::println("");
        std::println("Show all registry versions and metadata for a package.");
        return;
    }

    if (command == OutdatedTag) {
        std::println("Usage:");
        std::println("\t{} {} [-C <project-dir>]", context.name, OutdatedTag);
        std::println("");
        std::println("Compare bspm.lock with the newest compatible solution and newest registry versions.");
        return;
    }

    if (command == PackageTag) {
        std::println("Usage:");
        std::println("\t{} {} {} [package-dir|bspm.package]", context.name, PackageTag, ValidateTag);
        std::println("");
        std::println("Validate one registry package version, its dependency solution, source, and build recipe.");
        return;
    }

    if (command == RegistryTag) {
        std::println("Usage:");
        std::println("\t{} {} {} [registry-dir]", context.name, RegistryTag, ValidateTag);
        std::println("");
        std::println("Validate registry configuration, baselines, package versions, dependencies, and recipes.");
        return;
    }

    if (command == GraphTag) {
        std::println("Usage:");
        std::println("\t{} {} [dir|target|all] [options]", context.name, GraphTag);
        std::println("");
        std::println("Print discovered project targets, source units, module declarations, and imports.");
        std::println("Accepts the same build selection options as '{} {}'.", context.name, BuildTag);
        return;
    }

    if (command == CompileCommandsTag) {
        std::println("Usage:");
        std::println("\t{} {} [dir|target|all] [options]", context.name, CompileCommandsTag);
        std::println("");
        std::println("Write compile_commands.json for a folder target or configured project.");
        std::println("Accepts the same build selection options as '{} {}'.", context.name, BuildTag);
        return;
    }

    if (command == TestTag) {
        std::println("Usage:");
        std::println("\t{} {} [target] [-C <project-dir>] [options]", context.name, TestTag);
        std::println("");
        std::println("Build and run all local --test executables in declaration order or one named test.");
        std::println("Example: target math-tests tests --test --depends math");
        std::println("Options: -c <g++|clang++|msvc>, --debug, --release, -j/--jobs <count>, --locked, --offline, -v");
        return;
    }

    if (command == RunTag) {
        std::println("Usage:");
        std::println("\t{} {} [dir|target] [-v]", context.name, RunTag);
        std::println("");
        std::println("Run an existing executable for a folder or the selected project target.");
        return;
    }

    if (command == CleanTag) {
        std::println("Usage:");
        std::println("\t{} {} [dir|target|all] [-v]", context.name, CleanTag);
        std::println("");
        std::println("Remove generated files for [dir].");
        return;
    }

    std::println("Error: unknown help command '{}'", command);
}

auto version_command(Context& context) -> void {
    std::println("{} {}", context.name, context.version);
}

auto is_module_interface_extension(std::string_view extension) -> bool {
    return extension == ".cppm" || extension == ".ixx" || extension == ".mpp";
}

inline auto is_cppm(const fs::directory_entry& entry) -> bool {
    return is_module_interface_extension(entry.path().extension().string());
}

auto is_std_module_name(std::string_view module_name) -> bool {
    return module_name == StdModuleName || module_name == StdCompatModuleName;
}

auto ordered_std_module_references(const std::unordered_set<std::string>& imports) -> std::vector<std::string> {
    std::vector<std::string> references;
    if (imports.contains(StdModuleName) || imports.contains(StdCompatModuleName)) {
        references.push_back(StdModuleName);
    }
    if (imports.contains(StdCompatModuleName)) {
        references.push_back(StdCompatModuleName);
    }
    return references;
}

auto extract_import_names_from_file(std::string_view filename)
    -> std::tuple<std::vector<std::string>, std::vector<std::string>, std::vector<std::string>> {
    std::vector<std::string> library_names;
    std::vector<std::string> std_module_names;
    std::vector<std::string> module_names;

    std::ifstream file { std::data(filename) };
    if (!file) {
        std::println("Error: failed to open file '{}'", filename);
        return {};
    }

    std::regex import_sys_regex(R"(^\s*(?:export\s+)?import\s+<([^<>]+)>;)");
    std::regex import_module_regex(
        R"(^\s*(?:export\s+)?import\s+((?::[A-Za-z_][A-Za-z0-9_.]*)|(?:[A-Za-z_][A-Za-z0-9_:.]*))\s*;)");
    std::string line;

    while (std::getline(file, line)) {
        // match sys headers
        {
            std::smatch match;
            if (std::regex_search(line, match, import_sys_regex)) {
                std::string library_name = match[1];

                // TODO: maybe don't need to check
                auto it = std::find(std::begin(library_names), std::end(library_names), library_name);
                if (it == std::end(library_names)) {
                    library_names.push_back(library_name);
                }
            }
        }

        // match modules
        {
            std::smatch match;
            if (std::regex_search(line, match, import_module_regex)) {
                std::string module_name = match[1];
                if (is_std_module_name(module_name)) {
                    std_module_names.push_back(module_name);
                } else {
                    module_names.push_back(module_name);
                }
            }
        }
    }

    file.close();
    return { library_names, std_module_names, module_names };
}

auto extract_module_declaration_from_file(std::string_view filename) -> ModuleDeclaration {
    std::ifstream file { std::data(filename) };
    if (!file) {
        std::println("Error: failed to open file '{}'", filename);
        return {};
    }

    std::regex module_regex(R"(^\s*(export\s+)?module\s+([A-Za-z_][A-Za-z0-9_:.]*)\s*;)");
    std::string line;

    while (std::getline(file, line)) {
        std::smatch match;
        if (std::regex_search(line, match, module_regex)) {
            ModuleDeclaration declaration;
            declaration.name = match[2];

            const auto exported = match[1].matched;
            const auto partition = declaration.name.find(':') != std::string::npos;
            if (exported && partition) {
                declaration.kind = ModuleUnitKind::PartitionInterface;
            } else if (exported) {
                declaration.kind = ModuleUnitKind::PrimaryInterface;
            } else if (partition) {
                declaration.kind = ModuleUnitKind::InternalPartition;
            } else {
                declaration.kind = ModuleUnitKind::Implementation;
            }

            return declaration;
        }
    }

    return {};
}

auto primary_module_name(std::string_view module_name) -> std::string {
    const auto partition_separator = module_name.find(':');
    return std::string { module_name.substr(0, partition_separator) };
}

static auto process_units_imports(Context& context, const std::vector<fs::directory_entry>& entries) -> bool {
    context.compile_units.reserve(std::size(entries));

    std::vector<std::string> imports;
    std::vector<std::string> std_module_imports;
    bool success = true;

    for (auto& entry : entries) {
        CompileUnit unit;

        unit.file_path = entry.path();
        std::error_code ec;
        unit.relative_path = fs::relative(unit.file_path, context.source_dir, ec);
        if (ec) {
            unit.relative_path = unit.file_path.filename();
        }
        unit.file_name = unit.relative_path.generic_string();
        if (unit.is_c_source()) {
            context.compile_units.push_back(std::move(unit));
            continue;
        }

        auto [library_names, std_module_names, module_names] = extract_import_names_from_file(entry.path().string());
        const auto declaration = extract_module_declaration_from_file(entry.path().string());
        unit.module_name = declaration.name;
        unit.module_kind = declaration.kind;
        if (!library_names.empty()) {
            for (const auto& library_name : library_names) {
                if (std::find(std::begin(imports), std::end(imports), library_name) == std::end(imports)) {
                    imports.push_back(library_name);
                }
            }

            unit.imports.insert(std::begin(library_names), std::end(library_names));
        }

        if (!std_module_names.empty()) {
            std_module_imports.insert(
                std::end(std_module_imports), std::begin(std_module_names), std::end(std_module_names));

            unit.std_module_imports.insert(std::begin(std_module_names), std::end(std_module_names));
        }

        if (!module_names.empty()) {
            for (const auto& module_name : module_names) {
                if (!module_name.empty() && module_name.front() == ':') {
                    if (!unit.declares_module()) {
                        std::println("Error: '{}' imports local partition '{}' outside a module unit", unit.file_name,
                            module_name);
                        success = false;
                        continue;
                    }

                    unit.module_imports.insert(primary_module_name(unit.module_name) + module_name);
                    continue;
                }

                unit.module_imports.insert(module_name);
            }
        }

        context.compile_units.push_back(unit);
    }

    if (std::find(std::begin(std_module_imports), std::end(std_module_imports), StdCompatModuleName)
            != std::end(std_module_imports)
        && std::find(std::begin(std_module_imports), std::end(std_module_imports), StdModuleName)
            == std::end(std_module_imports)) {
        std_module_imports.push_back(StdModuleName);
    }

    std::sort(std::begin(std_module_imports), std::end(std_module_imports), [](const auto& a, const auto& b) {
        if (a == StdModuleName && b == StdCompatModuleName) {
            return true;
        }
        if (a == StdCompatModuleName && b == StdModuleName) {
            return false;
        }
        return a < b;
    });
    std_module_imports.erase(
        std::unique(std::begin(std_module_imports), std::end(std_module_imports)), std::end(std_module_imports));

    imports.insert(std::end(imports), std::begin(context.dependency_import_sys_headers),
        std::end(context.dependency_import_sys_headers));
    std::sort(std::begin(imports), std::end(imports));
    imports.erase(std::unique(std::begin(imports), std::end(imports)), std::end(imports));

    std_module_imports.insert(std::end(std_module_imports), std::begin(context.dependency_import_std_modules),
        std::end(context.dependency_import_std_modules));
    std::sort(std::begin(std_module_imports), std::end(std_module_imports), [](const auto& a, const auto& b) {
        if (a == StdModuleName && b == StdCompatModuleName) {
            return true;
        }
        if (a == StdCompatModuleName && b == StdModuleName) {
            return false;
        }
        return a < b;
    });
    std_module_imports.erase(
        std::unique(std::begin(std_module_imports), std::end(std_module_imports)), std::end(std_module_imports));

    context.import_sys_headers = imports;
    context.import_std_modules = std_module_imports;
    return success;
}

auto sort_units_by_dependency(Context& context) -> bool {
    std::unordered_map<std::string, std::size_t> importable_module_to_unit;
    for (std::size_t i = 0; i < context.compile_units.size(); ++i) {
        const auto& unit = context.compile_units[i];
        if (!unit.is_importable_module_unit()) {
            continue;
        }

        if (importable_module_to_unit.contains(unit.module_name)) {
            std::println("Error: importable module '{}' is defined more than once", unit.module_name);
            return false;
        }
        if (context.dependency_module_artifacts.contains(unit.module_name)) {
            std::println("Error: '{}' defines module '{}' already provided by a dependency",
                unit.file_name, unit.module_name);
            return false;
        }

        importable_module_to_unit[unit.module_name] = i;
    }

    enum class VisitState { NotVisited, Visiting, Visited };

    std::vector<VisitState> states(context.compile_units.size(), VisitState::NotVisited);
    std::vector<CompileUnit> sorted_units;
    sorted_units.reserve(context.compile_units.size());
    std::vector<std::size_t> visit_stack;

    auto dependencies_for_unit = [&](const CompileUnit& unit) {
        std::unordered_set<std::string> dependencies = unit.module_imports;
        if (unit.is_primary_implementation_unit()) {
            dependencies.insert(unit.module_name);
        }
        return dependencies;
    };

    std::function<bool(std::size_t)> visit = [&](std::size_t index) {
        if (states[index] == VisitState::Visited) {
            return true;
        }

        if (states[index] == VisitState::Visiting) {
            auto cycle_start = std::find(std::begin(visit_stack), std::end(visit_stack), index);
            std::string cycle;
            for (auto it = cycle_start; it != std::end(visit_stack); ++it) {
                if (!cycle.empty()) {
                    cycle += " -> ";
                }
                cycle += context.compile_units[*it].file_name;
            }
            if (!cycle.empty()) {
                cycle += " -> ";
            }
            cycle += context.compile_units[index].file_name;
            std::println("Error: cyclic module dependency: {}", cycle);
            return false;
        }

        states[index] = VisitState::Visiting;
        visit_stack.push_back(index);

        const auto& unit = context.compile_units[index];
        for (const auto& dependency : dependencies_for_unit(unit)) {
            auto it = importable_module_to_unit.find(dependency);
            if (it != importable_module_to_unit.end() && !visit(it->second)) {
                return false;
            }

            if (it == importable_module_to_unit.end() && unit.is_primary_implementation_unit()
                && dependency == unit.module_name) {
                std::println("Error: '{}' implements module '{}' but no primary interface unit was found",
                    unit.file_name, unit.module_name);
                return false;
            }

            if (it == importable_module_to_unit.end() && unit.declares_module()
                && dependency.find(':') != std::string::npos
                && primary_module_name(dependency) == primary_module_name(unit.module_name)) {
                std::println("Error: '{}' imports missing local partition '{}'", unit.file_name, dependency);
                return false;
            }
        }

        states[index] = VisitState::Visited;
        visit_stack.pop_back();
        sorted_units.push_back(context.compile_units[index]);
        return true;
    };

    for (std::size_t i = 0; i < context.compile_units.size(); ++i) {
        if (!visit(i)) {
            return false;
        }
    }

    context.compile_units = std::move(sorted_units);
    return true;
}

auto object_path(const Context& context, fs::path source_path) -> fs::path {
    std::error_code ec;
    auto relative_path = fs::relative(source_path, context.source_dir, ec);
    if (!context.target_subdir.empty() && (ec || relative_path.empty() || *relative_path.begin() == "..")) {
        // A --source outside the shared folder must not put objects above this profile.
        Fingerprint id;
        id.add(source_path.lexically_normal().generic_string());
        relative_path = fs::path { ".external" } / id.key() / source_path.filename();
    } else if (ec) {
        relative_path = source_path.filename();
    }

    // Keep the source extension so part.cc and part.cpp own distinct objects and depfiles.
    relative_path += context.object_extension;
    return relative_path;
}

auto target_is_library(const Context& context) -> bool {
    return context.target != Target::Bin;
}

auto shared_import_library_name(fs::path import_library, [[maybe_unused]] Compiler compiler) -> fs::path {
#if defined(_WIN32) || defined(_WIN64)
    if (compiler == Compiler::MSVC || compiler == Compiler::Clang) {
        import_library.replace_extension(".lib");
    }
#endif
    return import_library;
}

auto clang_module_pcm_path(std::string_view module_name) -> fs::path {
    std::string artifact_name { module_name };
    std::replace(artifact_name.begin(), artifact_name.end(), ':', '-');
    artifact_name += ".pcm";
    return artifact_name;
}

auto clang_header_pcm_path(std::string_view header) -> fs::path {
    auto path = fs::path { ".cache" } / header;
    path += ".pcm";
    return path;
}

auto msvc_module_ifc_path(std::string_view module_name) -> fs::path;

auto gcc_module_gcm_path(std::string_view module_name) -> fs::path {
    std::string artifact_name { module_name };
    std::replace(artifact_name.begin(), artifact_name.end(), ':', '-');
    artifact_name += ".gcm";
    return fs::path { "gcm.cache" } / artifact_name;
}

auto module_artifact_path(const Context& context, std::string_view module_name) -> fs::path {
    if (context.compiler == Compiler::Clang) {
        return context.build_dir / clang_module_pcm_path(module_name);
    }
    if (context.compiler == Compiler::MSVC) {
        return context.build_dir / msvc_module_ifc_path(module_name);
    }
    return context.build_dir / gcc_module_gcm_path(module_name);
}

auto ordered_dependency_module_artifacts(const Context& context) -> std::vector<std::pair<std::string, fs::path>> {
    std::vector<std::pair<std::string, fs::path>> artifacts(
        std::begin(context.dependency_module_artifacts), std::end(context.dependency_module_artifacts));
    std::sort(
        std::begin(artifacts), std::end(artifacts), [](const auto& a, const auto& b) { return a.first < b.first; });
    return artifacts;
}

auto append_dependency_clang_module_references(std::vector<std::string>& args, const Context& context) -> void {
    for (const auto& [module_name, artifact_path] : ordered_dependency_module_artifacts(context)) {
        args.push_back(
            quote_arg(std::string { "-fmodule-file=" } + module_name + "=" + artifact_path.generic_string()));
    }
}

auto append_previous_clang_module_references(
    std::vector<std::string>& args, const Context& context, std::size_t unit_index) -> void {
    for (std::size_t i = 0; i < unit_index; ++i) {
        const auto& unit = context.compile_units[i];
        if (!unit.is_importable_module_unit()) {
            continue;
        }

        args.push_back(std::string { "-fmodule-file=" } + unit.module_name + "="
            + clang_module_pcm_path(unit.module_name).generic_string());
    }
}

auto msvc_module_ifc_path(std::string_view module_name) -> fs::path {
    std::string artifact_name { module_name };
    std::replace(artifact_name.begin(), artifact_name.end(), ':', '-');
    artifact_name += ".ifc";
    return artifact_name;
}

auto msvc_header_ifc_path(std::string_view header) -> fs::path {
    fs::path path = fs::path { ".cache" } / fs::path { header };
    return path.replace_extension(".ifc");
}

auto msvc_header_object_path(std::string_view header) -> fs::path {
    fs::path path = fs::path { ".cache" } / fs::path { header };
    return path.replace_extension(".obj");
}

auto std_module_ifc_path(std::string_view module_name) -> fs::path;

auto find_unit_by_module(const Context& context, std::string_view module_name) -> const CompileUnit* {
    for (const auto& unit : context.compile_units) {
        if (unit.is_importable_module_unit() && unit.module_name == module_name) {
            return &unit;
        }
    }

    return nullptr;
}

auto collect_transitive_msvc_dependencies(const Context& context, std::string_view module_name,
    std::unordered_set<std::string>& visited_modules, std::unordered_set<std::string>& headers,
    std::unordered_set<std::string>& std_modules) -> void {
    if (visited_modules.contains(std::string { module_name })) {
        return;
    }

    visited_modules.insert(std::string { module_name });

    const auto* unit = find_unit_by_module(context, module_name);
    if (!unit) {
        return;
    }

    headers.insert(std::begin(unit->imports), std::end(unit->imports));
    std_modules.insert(std::begin(unit->std_module_imports), std::end(unit->std_module_imports));

    for (const auto& imported_module : unit->module_imports) {
        collect_transitive_msvc_dependencies(context, imported_module, visited_modules, headers, std_modules);
    }
}

auto append_msvc_header_unit_args(std::vector<std::string>& args, const std::unordered_set<std::string>& headers)
    -> void {
    for (const auto& header : headers) {
        args.push_back(std::string { "/headerUnit:angle" });
        args.push_back(header + "=" + msvc_header_ifc_path(header).string());
    }
}

auto append_msvc_std_module_reference_args(
    std::vector<std::string>& args, const std::unordered_set<std::string>& std_modules) -> void {
    for (const auto& imported_std_module : ordered_std_module_references(std_modules)) {
        args.push_back(std::string { "/reference" });
        args.push_back(imported_std_module + "=" + std_module_ifc_path(imported_std_module).string());
    }
}

auto append_msvc_module_reference_args(
    std::vector<std::string>& args, const Context& context, const std::unordered_set<std::string>& modules) -> void {
    std::vector<std::string> ordered_modules(std::begin(modules), std::end(modules));
    std::sort(std::begin(ordered_modules), std::end(ordered_modules));
    for (const auto& imported_module : ordered_modules) {
        args.push_back(std::string { "/reference" });
        if (auto artifact = context.dependency_module_artifacts.find(imported_module);
            artifact != std::end(context.dependency_module_artifacts)) {
            args.push_back(quote_arg(imported_module + "=" + artifact->second.generic_string()));
        } else {
            args.push_back(imported_module + "=" + msvc_module_ifc_path(imported_module).string());
        }
    }
}

auto append_msvc_import_args(std::vector<std::string>& args, const Context& context, const CompileUnit& unit) -> void {
    std::unordered_set<std::string> headers = unit.imports;
    std::unordered_set<std::string> std_modules = unit.std_module_imports;
    std::unordered_set<std::string> module_references = unit.module_imports;
    std::unordered_set<std::string> visited_modules;

    for (const auto& imported_module : unit.module_imports) {
        collect_transitive_msvc_dependencies(context, imported_module, visited_modules, headers, std_modules);
        module_references.insert(std::begin(visited_modules), std::end(visited_modules));
    }
    for (const auto& [module_name, _] : ordered_dependency_module_artifacts(context)) {
        module_references.insert(module_name);
    }

    append_msvc_header_unit_args(args, headers);
    append_msvc_std_module_reference_args(args, std_modules);
    append_msvc_module_reference_args(args, context, module_references);
}

auto std_module_artifact_name(std::string_view module_name, std::string_view extension) -> fs::path {
    std::string artifact_name { module_name };
    std::replace(artifact_name.begin(), artifact_name.end(), '.', '-');
    std::replace(artifact_name.begin(), artifact_name.end(), ':', '-');
    artifact_name += extension;
    return fs::path { ".cache" } / artifact_name;
}

auto std_module_pcm_path(std::string_view module_name) -> fs::path {
    return std_module_artifact_name(module_name, ".pcm");
}

auto std_module_ifc_path(std::string_view module_name) -> fs::path {
    return std_module_artifact_name(module_name, ".ifc");
}

auto std_module_object_path(std::string_view module_name) -> fs::path {
    return std_module_artifact_name(module_name, ".obj");
}

auto gcc_std_module_source(std::string_view module_name) -> std::string {
    if (module_name == StdModuleName) {
        return "bits/std.cc";
    }

    return "bits/std.compat.cc";
}

auto msvc_std_module_filename(std::string_view module_name) -> std::string {
    if (module_name == StdModuleName) {
        return "std.ixx";
    }

    return "std.compat.ixx";
}

auto find_msvc_std_module_source(std::string_view module_name) -> fs::path {
    const auto filename = msvc_std_module_filename(module_name);

    if (const char* vctools_dir = std::getenv("VCToolsInstallDir"); vctools_dir && *vctools_dir) {
        fs::path source = fs::path { vctools_dir } / "modules" / filename;
        std::error_code ec;
        if (fs::exists(source, ec)) {
            return source;
        }
    }

#if defined(_WIN32) || defined(_WIN64)
    for (const fs::path& root : {
             fs::path { "C:/Program Files/Microsoft Visual Studio" },
             fs::path { "C:/Program Files (x86)/Microsoft Visual Studio" },
         }) {
        fs::path source = find_file_recursively(root, filename);
        if (!source.empty()) {
            return source;
        }
    }
#endif

    return {};
}

auto clang_module_variable(std::string_view name) -> const char* {
    return name == StdModuleName ? "BSPM_STD_MODULE" : "BSPM_STD_COMPAT_MODULE";
}

auto find_clang_std_module_source(std::string_view module_name) -> fs::path {
    if (const char* source_path = std::getenv(clang_module_variable(module_name)); source_path && *source_path) {
        return source_path;
    }

    return find_msvc_std_module_source(module_name);
}

auto check_std_module_source(Compiler compiler, std::string_view name, const fs::path& source, bool advisory) -> bool {
    std::error_code ec;
    if (fs::is_regular_file(source, ec)) {
        if (advisory) {
            print_doctor_check("ok", name, source.string());
        }
        return true;
    }

    const auto hint = compiler == Compiler::Clang
        ? std::format("Set {} to the absolute path of the module source.", clang_module_variable(name))
        : std::format("Install the Visual Studio C++ tools containing modules/{}.", msvc_std_module_filename(name));
    const auto detail = std::format("couldn't find source for standard library module '{}'{}. {}", name,
        source.empty() ? std::string {} : std::format(" at '{}'", source.string()), hint);
    if (advisory) {
        print_doctor_check("warn", name, detail);
    } else {
        std::println("Error: {}", detail);
    }
    return false;
}

auto doctor_compiler_details(Context& context) -> bool {
    print_doctor_check("note", "compiler version", context.cpp_c);
    // cl prints its version when invoked without arguments.
    std::vector<std::string> args;
    if (context.compiler != Compiler::MSVC) {
        args.emplace_back("--version");
    }
    if (!execute_command(context, context.cpp_c, args)) {
        print_doctor_check("fail", "compiler version", "Check that the selected compiler can run in this shell.");
        return false;
    }

    // These checks are advisory. Ordinary sources do not need module support.
    if (context.compiler == Compiler::GCC) {
#if defined(_WIN32) || defined(_WIN64)
        const std::string null_device = "NUL";
#else
        const std::string null_device = "/dev/null";
#endif
        args = { context.cpp_standard, "-fmodules", "-fsyntax-only", "-x", "c++", null_device };
        if (spawn_process(context.cpp_c, args) != 0) {
            print_doctor_check("warn", "GCC modules",
                "The -fmodules probe failed. Use GCC 15 or newer for modules and header units.");
            return true;
        }
        print_doctor_check("ok", "GCC modules", "g++ accepts -fmodules");
        for (const auto* name : { StdModuleName, StdCompatModuleName }) {
            const auto source = gcc_std_module_source(name);
            args = { context.cpp_standard, "-fmodules", "-fsearch-include-path", "-E", "-x", "c++", source, "-o", null_device };
            if (spawn_process(context.cpp_c, args) == 0) {
                print_doctor_check("ok", name, source);
            } else {
                print_doctor_check("warn", name,
                    std::format("Cannot preprocess {}. Check the matching libstdc++ installation.", source));
            }
        }
    } else {
        for (const auto* name : { StdModuleName, StdCompatModuleName }) {
            const auto source = context.compiler == Compiler::Clang ? find_clang_std_module_source(name)
                                                                   : find_msvc_std_module_source(name);
            check_std_module_source(context.compiler, name, source, true);
        }
    }
    return true;
}

auto prepare_std_module_imports(Context& context) -> bool {
    if (context.import_std_modules.empty()) {
        return true;
    }

    if (context.compiler == Compiler::Clang || context.compiler == Compiler::MSVC) {
        if (!fs::exists(".cache")) {
            fs::create_directory(".cache");
        }
    }

    for (const auto& module_name : context.import_std_modules) {
        if (context.compiler == Compiler::GCC) {
            // GCC chooses implementation-specific paths under gcm.cache for standard modules.
            // Keep this step eager until those artifacts can be identified portably.
            if (!execute_command(context, context.cpp_c,
                    std::array { context.cpp_standard, context.cpp_flags, std::string { "-fsearch-include-path" },
                        std::string { "-c" }, gcc_std_module_source(module_name) })) {
                std::println("Hint: 'import {}' needs {} from libstdc++. Check 'bspm doctor -c g++ -v'.",
                    module_name, gcc_std_module_source(module_name));
                return false;
            }
        } else if (context.compiler == Compiler::Clang) {
            auto source = find_clang_std_module_source(module_name);
            if (!check_std_module_source(context.compiler, module_name, source, false)) {
                return false;
            }

            if (!fs::exists(".cache/clang-module-cache")) {
                fs::create_directories(".cache/clang-module-cache");
            }

            std::vector<std::string> args {
                context.cpp_standard,
                context.cpp_flags,
                std::string { "-Wno-reserved-module-identifier" },
                std::string { "-Wno-include-angled-in-module-purview" },
                std::string { "-fmodules-cache-path=.cache/clang-module-cache" },
            };

            if (module_name == StdCompatModuleName) {
                args.push_back(
                    std::string { "-fmodule-file=std=" } + std_module_pcm_path(StdModuleName).generic_string());
            }

            args.push_back("-x");
            args.push_back("c++-module");
            args.push_back("--precompile");
            args.push_back(path_arg(source));
            args.push_back("-o");
            args.push_back(path_arg(std_module_pcm_path(module_name)));

            std::vector<fs::path> outputs { std_module_pcm_path(module_name) };
            std::vector<fs::path> inputs { source };
            if (module_name == StdCompatModuleName) {
                inputs.push_back(std_module_pcm_path(StdModuleName));
            }

            if (!execute_incremental_command(context, context.cpp_c, args, outputs, inputs,
                    std::string { "standard module " } + module_name)) {
                return false;
            }
        } else if (context.compiler == Compiler::MSVC) {
            auto source = find_msvc_std_module_source(module_name);
            if (!check_std_module_source(context.compiler, module_name, source, false)) {
                return false;
            }

            std::vector<std::string> args {
                context.cpp_standard,
                context.cpp_flags,
                std::string { "/c" },
                std::string { "/TP" },
                std::string { "/interface" },
            };

            if (module_name == StdCompatModuleName) {
                args.push_back(std::string { "/reference" });
                args.push_back(std::string { "std=" } + std_module_ifc_path(StdModuleName).string());
            }

            args.push_back(path_arg(source));
            args.push_back(std::string { "/ifcOutput" });
            args.push_back(std_module_ifc_path(module_name).string());
            args.push_back(std::string { "/Fo" } + std_module_object_path(module_name).string());

            const auto depfile = compile_depfile_path(std_module_object_path(module_name));
            args.push_back("/sourceDependencies");
            args.push_back(path_arg(depfile));
            std::vector<fs::path> outputs { std_module_ifc_path(module_name), std_module_object_path(module_name), depfile };
            std::vector<fs::path> inputs { source };
            if (module_name == StdCompatModuleName) {
                inputs.push_back(std_module_ifc_path(StdModuleName));
            }

            if (!execute_incremental_command(context, context.cpp_c, args, outputs, inputs,
                    std::string { "standard module " } + module_name, depfile)) {
                return false;
            }
        }
    }

    return true;
}

auto path_has_strict_suffix(const fs::path& path, const fs::path& suffix) -> bool {
    const std::vector<fs::path> path_parts { std::begin(path), std::end(path) };
    const std::vector<fs::path> suffix_parts { std::begin(suffix), std::end(suffix) };
    if (path_parts.size() <= suffix_parts.size()) {
        return false;
    }

    return std::equal(std::crbegin(suffix_parts), std::crend(suffix_parts), std::crbegin(path_parts));
}

auto find_gcc_header_unit_artifacts(
    const Context& context, std::string_view header, std::vector<fs::path>& artifacts) -> bool {
    artifacts.clear();
    const auto cache_path = context.build_dir / "gcm.cache";
    std::error_code ec;
    const auto cache_exists = fs::exists(cache_path, ec);
    if (ec) {
        std::println("Error: couldn't inspect '{}': {}", cache_path.string(), ec.message());
        return false;
    }
    if (!cache_exists) {
        return true;
    }

    const fs::path expected_suffix { std::string { header } + ".gcm" };
    for (fs::recursive_directory_iterator it {
             cache_path, fs::directory_options::skip_permission_denied, ec },
         end;
        !ec && it != end; it.increment(ec)) {
        std::error_code entry_ec;
        if (!it->is_regular_file(entry_ec)) {
            continue;
        }

        auto relative_path = fs::relative(it->path(), cache_path, entry_ec);
        if (!entry_ec && path_has_strict_suffix(relative_path, expected_suffix)) {
            artifacts.push_back(it->path());
        }
    }
    if (ec) {
        std::println("Error: couldn't inspect '{}': {}", cache_path.string(), ec.message());
        return false;
    }

    std::sort(std::begin(artifacts), std::end(artifacts));
    return true;
}

auto prepare_gcc_header_unit(
    Context& context, std::string_view header, std::span<const std::string> args) -> bool {
    const auto invocation = make_process_invocation(context, context.cpp_c, args);
    const std::array<fs::path, 0> inputs {};
    std::vector<fs::path> artifacts;
    if (!context.dry_run && !find_gcc_header_unit_artifacts(context, header, artifacts)) {
        return false;
    }

    for (const auto& artifact : artifacts) {
        const std::array outputs { artifact };
        const auto signature = build_step_signature(invocation.display_command, outputs, inputs);
        if (step_is_up_to_date(context, outputs, signature)) {
            context.gcc_header_unit_outputs[std::string { header }] = artifact;
            if (context.verbose) {
                std::println("up to date: header unit <{}>", header);
            }
            return true;
        }
    }

    if (!begin_build_update(context)) {
        return false;
    }
    if (!context.dry_run) {
        for (const auto& artifact : artifacts) {
            std::error_code ec;
            fs::remove(artifact, ec);
            if (ec) {
                std::println("Error: couldn't remove stale GCC header unit '{}': {}", artifact.string(), ec.message());
                return false;
            }
        }
    }

    if (!execute_process_invocation(context, invocation, std::format("header unit <{}>", header))) {
        return false;
    }
    if (context.dry_run) {
        return true;
    }

    if (!find_gcc_header_unit_artifacts(context, header, artifacts)) {
        return false;
    }
    if (artifacts.size() != 1) {
        std::println("Error: expected GCC to produce one cache artifact for header unit <{}>, found {}", header,
            artifacts.size());
        return false;
    }

    const std::array outputs { artifacts.front() };
    const auto signature = build_step_signature(invocation.display_command, outputs, inputs);
    record_build_step(context, outputs, signature);
    context.gcc_header_unit_outputs[std::string { header }] = artifacts.front();
    return true;
}

auto is_ignored_source_directory(const fs::path& path) -> bool {
    const auto name = path.filename().string();
    if (name.empty()) {
        return false;
    }

    return name == "build" || name == "gcm.cache" || name == ".cache" || name == ".git" || name.front() == '.';
}

auto is_source_file(const fs::path& path) -> bool {
    const auto extension = path.extension().string();
    return extension == ".c" || extension == ".cpp" || extension == ".cc" || extension == ".cxx" || extension == ".c++"
        || is_module_interface_extension(extension);
}

auto source_filter_root(const Context& context, const fs::path& filter) -> fs::path {
    return filter.is_absolute() ? filter : context.source_dir / filter;
}

auto target_relative_path(const Context& context, const fs::path& path) -> fs::path {
    return path.is_absolute() ? path : context.source_dir / path;
}

auto relative_filter_path(const Context& context, const fs::path& path) -> fs::path {
    const auto absolute_path = path.is_absolute() ? path : context.source_dir / path;
    std::error_code ec;
    auto relative_path = fs::relative(absolute_path, context.source_dir, ec);
    return ec ? path.lexically_normal() : relative_path.lexically_normal();
}

auto path_is_within_or_equal(const fs::path& path, const fs::path& parent) -> bool {
    auto path_string = path.lexically_normal().generic_string();
    auto parent_string = parent.lexically_normal().generic_string();
    if (parent_string == ".") {
        return true;
    }
    if (path_string == parent_string) {
        return true;
    }
    if (!parent_string.ends_with('/')) {
        parent_string.push_back('/');
    }
    return path_string.starts_with(parent_string);
}

auto is_excluded_source_path(const Context& context, const fs::path& path) -> bool {
    if (context.exclude_filters.empty()) {
        return false;
    }

    const auto relative_path = relative_filter_path(context, path);
    for (const auto& filter : context.exclude_filters) {
        if (path_is_within_or_equal(relative_path, relative_filter_path(context, filter))) {
            return true;
        }
    }
    return false;
}

auto append_source_entry(const Context& context, const fs::directory_entry& entry,
    std::vector<fs::directory_entry>& entries) -> void {
    if (!is_source_file(entry.path()) || is_excluded_source_path(context, entry.path())) {
        return;
    }

    if (context.verbose) {
        std::error_code relative_ec;
        auto relative_path = fs::relative(entry.path(), context.source_dir, relative_ec);
        std::println("entry: {}", relative_ec ? entry.path().filename().string() : relative_path.generic_string());
    }

    if (std::none_of(std::begin(entries), std::end(entries),
            [&](const auto& existing) { return existing.path() == entry.path(); })) {
        entries.push_back(entry);
    }
}

auto append_source_entries_from_root(
    const Context& context, const fs::path& root, std::vector<fs::directory_entry>& entries, std::error_code& ec)
    -> bool {
    if (is_excluded_source_path(context, root)) {
        return true;
    }

    if (fs::is_regular_file(root, ec)) {
        append_source_entry(context, fs::directory_entry { root }, entries);
        return !ec;
    }

    if (!fs::is_directory(root, ec)) {
        std::println("Error: source path '{}' is not a file or directory", root.string());
        return false;
    }

    for (fs::recursive_directory_iterator it { root, fs::directory_options::skip_permission_denied, ec }, end;
        !ec && it != end; it.increment(ec)) {
        if (it->is_directory(ec)) {
            if (is_ignored_source_directory(it->path()) || is_excluded_source_path(context, it->path())) {
                it.disable_recursion_pending();
            }
            continue;
        }

        if (!it->is_regular_file(ec)) {
            continue;
        }

        append_source_entry(context, *it, entries);
    }

    return !ec;
}

auto collect_source_entries(const Context& context, std::vector<fs::directory_entry>& entries) -> bool {
    const auto collect = [&](const fs::path& root) {
        std::error_code ec;
        if (append_source_entries_from_root(context, root, entries, ec)) {
            return true;
        }
        if (ec) {
            std::println("Error: couldn't inspect '{}': {}", root.string(), ec.message());
        }
        return false;
    };
    if (context.source_filters.empty()) {
        return collect(context.source_dir);
    }
    for (const auto& filter : context.source_filters) {
        if (!collect(source_filter_root(context, filter))) {
            return false;
        }
    }
    return true;
}

auto module_unit_kind_name(ModuleUnitKind kind) -> std::string_view {
    switch (kind) {
    case ModuleUnitKind::None:
        return "source";
    case ModuleUnitKind::PrimaryInterface:
        return "primary interface";
    case ModuleUnitKind::Implementation:
        return "implementation";
    case ModuleUnitKind::PartitionInterface:
        return "partition interface";
    case ModuleUnitKind::InternalPartition:
        return "internal partition";
    }

    return "unknown";
}

auto target_kind_name(Target target) -> std::string_view {
    switch (target) {
    case Target::Bin:
        return "bin";
    case Target::Lib:
        return "lib";
    case Target::Shared:
        return "shared";
    case Target::HeaderOnly:
        return "header-only";
    }

    return "unknown";
}

auto sorted_strings(const std::unordered_set<std::string>& values) -> std::vector<std::string> {
    std::vector<std::string> sorted { std::begin(values), std::end(values) };
    std::sort(std::begin(sorted), std::end(sorted));
    return sorted;
}

auto print_named_list(std::string_view label, const std::vector<std::string>& values) -> void {
    if (values.empty()) {
        return;
    }

    std::print("    {}:", label);
    for (const auto& value : values) {
        std::print(" {}", value);
    }
    std::println("");
}

auto check_header_directories(const Context& context, const fs::path& root, const fs::path& package_root = {}) -> bool {
    // Resolve both sides of the containment check, including Windows short names in TEMP.
    std::error_code ec;
    const auto source = package_root.empty() ? fs::path {} : fs::canonical(package_root, ec);
    if (ec) {
        std::println("Error: cannot resolve package source '{}': {}", package_root.string(), ec.message());
        return false;
    }
    for (const auto& include : context.public_include_dirs) {
        const auto path = fs::canonical(root / include, ec);
        if (ec || !fs::is_directory(path, ec) || (!source.empty()
                && (include.has_root_path() || !path_is_within_or_equal(path, source)))) {
            std::println("Error: invalid --header-only include directory '{}' in '{}'", include.string(), root.string());
            return false;
        }
    }
    return true;
}

auto msvc_charset_configured(const Context& context) -> bool {
    auto is_charset = [](std::string_view flag) {
        if (!flag.starts_with('/') && !flag.starts_with('-')) {
            return false;
        }
        flag.remove_prefix(1);
        return flag == "utf-8" || flag.starts_with("source-charset:") || flag.starts_with("execution-charset:");
    };
    auto contains_charset = [&](std::string_view flags) {
        std::vector<std::string> tokens;
        return split_argument_tokens(flags, tokens) && std::ranges::any_of(tokens, is_charset);
    };
    for (const auto* name : { "CL", "_CL_" }) {
        if (const char* flags = std::getenv(name); flags && contains_charset(flags)) {
            return true;
        }
    }
    return std::ranges::any_of(context.user_cxx_flags, contains_charset)
        || std::ranges::any_of(context.public_flags.compile, is_charset);
}

auto prepare_build_plan(Context& context, fs::path dir) -> bool {
    dir = !dir.empty() ? dir : ".";

    auto search_path = fs::absolute(dir);
    if (!fs::exists(search_path) || !fs::is_directory(search_path)) {
        std::println("Error: '{}' not exists!", search_path.string());
        return false;
    }

    configure_target_paths(context, search_path);
    if (context.target == Target::HeaderOnly) {
        return check_header_directories(context, context.source_dir);
    }

    // Check after merging dependencies so public charset flags take precedence.
    if (context.compiler == Compiler::MSVC && !msvc_charset_configured(context)) {
        context.cpp_flags += " /utf-8";
        context.c_flags += " /utf-8";
    }

    std::vector<fs::directory_entry> entries;
    if (!collect_source_entries(context, entries)) {
        return false;
    }
    if (entries.empty() && !context.package_output.empty()) {
        std::println("Error: no package sources found in '{}'", context.source_dir.string());
        return false;
    }

    // Sort module interfaces first, then keep the initial order deterministic.
    std::sort(std::begin(entries), std::end(entries), [&context](const auto& a, const auto& b) {
        if (is_cppm(a) != is_cppm(b)) {
            return is_cppm(a);
        }

        std::error_code a_ec;
        std::error_code b_ec;
        auto a_path = fs::relative(a.path(), context.source_dir, a_ec);
        auto b_path = fs::relative(b.path(), context.source_dir, b_ec);
        return (a_ec ? a.path() : a_path).generic_string() < (b_ec ? b.path() : b_path).generic_string();
    });

    if (!process_units_imports(context, entries)) {
        return false;
    }

    // GCC 14 rejects -fmodules even for ordinary sources. Decide after scanning the target.
    if (context.compiler == Compiler::GCC) {
        const bool uses_modules = !context.import_sys_headers.empty() || !context.import_std_modules.empty()
            || std::ranges::any_of(context.compile_units, [](const CompileUnit& unit) {
                   return unit.declares_module() || !unit.module_imports.empty();
               });
        if (uses_modules) {
            context.cpp_flags += " -fmodules";
        }
    }

    return sort_units_by_dependency(context);
}

auto print_build_graph(const Context& context, std::string_view target_name = {}) -> void {
    if (!target_name.empty()) {
        std::println("target: {}", target_name);
    }
    std::println("source: {}", context.source_dir.string());
    if (context.target == Target::HeaderOnly) {
        for (const auto& include : context.public_include_dirs) {
            std::println("public include: {}", target_relative_path(context, include).string());
        }
    } else {
        std::println("build: {}", context.build_dir.string());
        std::println("output: {}", context.output_name);
    }
    std::println("type: {}", target_kind_name(context.target));
    std::println("compiler: {}", context.cpp_c);

    print_named_list("header units", context.import_sys_headers);
    print_named_list("std modules", context.import_std_modules);

    if (context.compile_units.empty()) {
        std::println("units: none");
        return;
    }

    std::println("units:");
    for (std::size_t index = 0; index < context.compile_units.size(); ++index) {
        const auto& unit = context.compile_units[index];
        std::println("  {}. {} [{}]", index + 1, unit.file_name,
            unit.is_c_source() ? "C" : module_unit_kind_name(unit.module_kind));
        if (!unit.module_name.empty()) {
            std::println("    provides: {}", unit.module_name);
        }
        print_named_list("imports", sorted_strings(unit.imports));
        print_named_list("std imports", sorted_strings(unit.std_module_imports));
        print_named_list("module imports", sorted_strings(unit.module_imports));
    }
}

auto ensure_parent_directory(const fs::path& path) -> bool {
    if (path.parent_path().empty()) {
        return true;
    }

    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (ec) {
        std::println("Error: couldn't create '{}': {}", path.parent_path().string(), ec.message());
        return false;
    }

    return true;
}

auto prepare_gcc_header_cache(Context& context) -> bool {
    // GCC may translate an ordinary #include to an import while a header is
    // cached. Header units live below the named modules in the cache root.
    Fingerprint headers;
    for (const auto& name : context.import_sys_headers) {
        headers.add(name);
    }
    const std::string key = "GCC header set";
    if (context.build_state.signatures[key] == headers.key()) {
        return true;
    }
    if (!begin_build_update(context)) {
        return false;
    }

    const auto cache = context.build_dir / "gcm.cache";
    std::error_code ec;
    if (fs::exists(cache, ec)) {
        for (fs::recursive_directory_iterator it { cache, ec }, end; !ec && it != end; it.increment(ec)) {
            if (it.depth() > 0 && it->path().extension() == ".gcm" && it->is_regular_file(ec)) {
                fs::remove(it->path(), ec);
            }
            if (ec) {
                break;
            }
        }
    }
    if (ec) {
        std::println("Error: couldn't refresh GCC header units: {}", ec.message());
        return false;
    }
    context.build_state.signatures[key] = headers.key();
    return true;
}

auto prepare_dependency_artifacts(Context& context) -> bool {
    if (context.dry_run) {
        return true;
    }

    auto copy = [&](const fs::path& source, const fs::path& destination) {
        const std::array inputs { source };
        const std::array outputs { destination };
        auto signature = [&] { return build_step_signature("copy", outputs, inputs); };
        if (step_is_up_to_date(context, outputs, signature())) {
            return true;
        }
        if (!ensure_parent_directory(destination) || !begin_build_update(context)) {
            return false;
        }
        std::error_code ec;
        fs::copy_file(source, destination, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            std::println("Error: couldn't copy '{}' to '{}': {}", source.string(), destination.string(), ec.message());
            return false;
        }
        record_build_step(context, outputs, signature());
        return true;
    };

    if (context.compiler == Compiler::GCC) {
        for (const auto& unit : context.compile_units) {
            for (const auto& name : unit.module_imports) {
                if (!find_unit_by_module(context, name) && !context.dependency_module_artifacts.contains(name)
                    && fs::is_regular_file(module_artifact_path(context, name))) {
                    std::println("Error: '{}' imports '{}' but its provider is missing from the build", unit.file_name, name);
                    return false;
                }
            }
        }
        if (!prepare_gcc_header_cache(context)) {
            return false;
        }
        for (const auto& [name, artifact] : context.dependency_module_artifacts) {
            if (!copy(artifact, module_artifact_path(context, name))) {
                return false;
            }
        }
    }

#if defined(_WIN32) || defined(_WIN64)
    for (const auto& runtime_input : context.dependency_runtime_inputs) {
        if (!copy(runtime_input, context.build_dir / runtime_input.filename())) {
            return false;
        }
    }
#endif
    return true;
}

auto append_header_unit_inputs(std::vector<fs::path>& inputs, const Context& context, const CompileUnit& unit) -> void {
    if (context.compiler == Compiler::GCC) {
        for (const auto& header : unit.imports) {
            if (auto artifact = context.gcc_header_unit_outputs.find(header);
                artifact != std::end(context.gcc_header_unit_outputs)) {
                inputs.push_back(artifact->second);
            }
        }
    } else if (context.compiler == Compiler::Clang) {
        for (const auto& header : unit.imports) {
            inputs.push_back(clang_header_pcm_path(header));
        }
    } else if (context.compiler == Compiler::MSVC) {
        for (const auto& header : unit.imports) {
            inputs.push_back(msvc_header_ifc_path(header));
        }
    }
}

auto append_std_module_inputs(std::vector<fs::path>& inputs, const Context& context, const CompileUnit& unit) -> void {
    if (context.compiler == Compiler::Clang) {
        for (const auto& module_name : unit.std_module_imports) {
            inputs.push_back(std_module_pcm_path(module_name));
        }
    } else if (context.compiler == Compiler::MSVC) {
        for (const auto& module_name : unit.std_module_imports) {
            inputs.push_back(std_module_ifc_path(module_name));
        }
    }
}

auto compile_unit_inputs(const Context& context, const CompileUnit& unit) -> std::vector<fs::path> {
    std::vector<fs::path> inputs { unit.file_path };
    append_header_unit_inputs(inputs, context, unit);
    append_std_module_inputs(inputs, context, unit);

    // Independent providers can be compiling concurrently in the same level.
    std::unordered_set<std::string> modules;
    std::function<void(const std::string&)> visit = [&](const std::string& name) {
        if (!modules.insert(name).second) {
            return;
        }
        if (const auto* provider = find_unit_by_module(context, name)) {
            inputs.push_back(module_artifact_path(context, name));
            for (const auto& dependency : provider->module_imports) {
                visit(dependency);
            }
        } else if (auto it = context.dependency_module_artifacts.find(name);
                   it != context.dependency_module_artifacts.end()) {
            inputs.push_back(it->second);
        }
    };
    if (unit.is_primary_implementation_unit()) {
        visit(unit.module_name);
    }
    for (const auto& name : unit.module_imports) {
        visit(name);
    }
    std::sort(inputs.begin() + 1, inputs.end());
    return inputs;
}

auto compile_unit_outputs(const Context& context, const CompileUnit& unit, const fs::path& unit_object_path)
    -> std::vector<fs::path> {
    std::vector<fs::path> outputs { unit_object_path };
    if (unit.is_importable_module_unit()) {
        outputs.push_back(module_artifact_path(context, unit.module_name));
    }
    return outputs;
}

auto link_outputs(const Context& context) -> std::vector<fs::path> {
    std::vector<fs::path> outputs { context.output_name };
#if defined(_WIN32) || defined(_WIN64)
    if (context.target == Target::Shared && (context.compiler == Compiler::MSVC || context.compiler == Compiler::Clang)) {
        const auto import_library = shared_import_library_name(context.output_name, context.compiler);
        if (import_library != context.output_name) {
            outputs.push_back(import_library);
        }
    }
#endif
    return outputs;
}

auto append_clang_unit_import_args(
    std::vector<std::string>& args, const Context& context, const CompileUnit& unit, std::size_t unit_index) -> void {
    for (const auto& header : unit.imports) {
        args.push_back(quote_arg("-fmodule-file=" + clang_header_pcm_path(header).generic_string()));
    }

    for (const auto& imported_std_module : ordered_std_module_references(unit.std_module_imports)) {
        args.push_back(std::string { "-fmodule-file=" } + imported_std_module + "="
            + std_module_pcm_path(imported_std_module).generic_string());
    }

    append_dependency_clang_module_references(args, context);
    append_previous_clang_module_references(args, context, unit_index);
}

auto append_non_msvc_source_compile_args(std::vector<std::string>& args, const CompileUnit& unit,
    const fs::path& unit_object_path, std::string_view extension) -> void {
    if (is_module_interface_extension(extension)) {
        args.push_back(std::string { "-xc++" });
    }

    args.push_back(std::string { "-c" });
    args.push_back(path_arg(unit.file_path));
    args.push_back(std::string { "-o" });
    args.push_back(path_arg(unit_object_path));
}

auto append_user_compile_args(std::vector<std::string>& args, const Context& context) -> void {
    args.insert(std::end(args), std::begin(context.user_cxx_flags), std::end(context.user_cxx_flags));
    for (const auto& flag : context.public_flags.compile) {
        args.push_back(quote_arg(flag));
    }

    for (const auto& define : context.defines) {
        args.push_back(quote_arg((context.compiler == Compiler::MSVC ? "/D" : "-D") + define));
    }

    for (const auto& include_dir : context.include_dirs) {
        if (context.compiler == Compiler::MSVC) {
            args.push_back(std::string { "/I" });
        } else {
            args.push_back(std::string { "-I" });
        }
        args.push_back(path_arg(target_relative_path(context, include_dir)));
    }
}

auto append_user_link_args(std::vector<std::string>& args, const Context& context) -> void {
    args.insert(std::end(args), std::begin(context.user_ld_flags), std::end(context.user_ld_flags));
    for (const auto& flag : context.public_flags.link) {
        args.push_back(quote_arg(flag));
    }
    // A consumer can select its compiler after reading the dependency's recipe.
    for (const auto& library : context.public_flags.libraries) {
        args.push_back(context.compiler == Compiler::MSVC ? library + ".lib" : "-l" + library);
    }
}

auto source_compile_plan_for_unit(const Context& context, std::size_t unit_index) -> SourceCompilePlan {
    const auto& unit = context.compile_units[unit_index];
    const auto unit_object_path = object_path(context, unit.file_path);
    const auto extension = unit.file_path.extension().string();

    if (unit.is_importable_module_unit() && context.compiler == Compiler::Clang) {
        SourceCompilePlan plan {
            .compiler = context.cpp_c,
            .args = {
                context.cpp_standard,
                context.cpp_flags,
                std::string { "-xc++" },
                std::string { "-xc++-module" },
                std::string { "--precompile" },
                std::string { "-Wno-experimental-header-units" },
            },
            .output = clang_module_pcm_path(unit.module_name),
            .depfile = compile_depfile_path(clang_module_pcm_path(unit.module_name)),
        };
        append_user_compile_args(plan.args, context);
        append_clang_unit_import_args(plan.args, context, unit, unit_index);
        append_non_msvc_depfile_args(plan.args, plan.depfile);
        plan.args.push_back(path_arg(unit.file_path));
        plan.args.push_back(std::string { "-o" });
        plan.args.push_back(plan.output.generic_string());
        return plan;
    }

    const bool c_source = unit.is_c_source();
    const auto c_standard = context.compiler == Compiler::MSVC ? "/std:c17" : "-std=c17";
    SourceCompilePlan plan {
        .compiler = c_source ? context.cc : context.cpp_c,
        .args = { c_source ? c_standard : context.cpp_standard, c_source ? context.c_flags : context.cpp_flags },
        .output = unit_object_path,
        .depfile = compile_depfile_path(unit_object_path),
    };
    if (context.compiler == Compiler::MSVC) {
        plan.args.push_back("/sourceDependencies");
        plan.args.push_back(path_arg(plan.depfile));
    }
    append_user_compile_args(plan.args, context);

    if (unit.is_importable_module_unit()) {
        if (context.compiler == Compiler::MSVC) {
            plan.args.push_back(std::string { "/c" });
            plan.args.push_back(std::string { "/TP" });
            if (unit.module_kind == ModuleUnitKind::InternalPartition) {
                plan.args.push_back(std::string { "/internalPartition" });
            } else {
                plan.args.push_back(std::string { "/interface" });
            }

            append_msvc_import_args(plan.args, context, unit);

            plan.args.push_back(std::string { "/ifcOutput" });
            plan.args.push_back(msvc_module_ifc_path(unit.module_name).string());
            plan.args.push_back(quote_arg("/Fo" + unit_object_path.generic_string()));
            plan.args.push_back(path_arg(unit.file_path));
        } else {
            append_non_msvc_depfile_args(plan.args, plan.depfile);
            plan.args.push_back(std::string { "-xc++" });
            plan.args.push_back(std::string { "-c" });
            plan.args.push_back(path_arg(unit.file_path));
            plan.args.push_back(std::string { "-o" });
            plan.args.push_back(path_arg(unit_object_path));
        }
        return plan;
    }

    if (context.compiler == Compiler::MSVC) {
        plan.args.push_back(std::string { "/c" });
        plan.args.push_back(c_source ? "/TC" : "/TP");
        if (!c_source) {
            append_msvc_import_args(plan.args, context, unit);
        }
        plan.args.push_back(quote_arg("/Fo" + unit_object_path.generic_string()));
        plan.args.push_back(path_arg(unit.file_path));
    } else if (context.compiler == Compiler::Clang && !c_source) {
        plan.args.push_back("-Wno-experimental-header-units");
        append_clang_unit_import_args(plan.args, context, unit, unit_index);
        append_non_msvc_depfile_args(plan.args, plan.depfile);
        append_non_msvc_source_compile_args(plan.args, unit, unit_object_path, extension);
    } else {
        append_non_msvc_depfile_args(plan.args, plan.depfile);
        append_non_msvc_source_compile_args(plan.args, unit, unit_object_path, extension);
    }

    return plan;
}

auto json_escape(std::string_view value) -> std::string {
    std::string escaped;
    escaped.reserve(value.size());
    for (char ch : value) {
        switch (ch) {
        case '\\':
            escaped += "\\\\";
            break;
        case '"':
            escaped += "\\\"";
            break;
        case '\b':
            escaped += "\\b";
            break;
        case '\f':
            escaped += "\\f";
            break;
        case '\n':
            escaped += "\\n";
            break;
        case '\r':
            escaped += "\\r";
            break;
        case '\t':
            escaped += "\\t";
            break;
        default:
            if (static_cast<unsigned char>(ch) < 0x20) {
                std::format_to(std::back_inserter(escaped), "\\u{:04x}", static_cast<unsigned char>(ch));
            } else {
                escaped.push_back(ch);
            }
            break;
        }
    }
    return escaped;
}

auto append_compile_commands(const Context& context, std::vector<CompileCommandEntry>& entries) -> bool {
    for (std::size_t unit_index = 0; unit_index < context.compile_units.size(); ++unit_index) {
        const auto& unit = context.compile_units[unit_index];
        const auto plan = source_compile_plan_for_unit(context, unit_index);
        const auto invocation = make_process_invocation(context, plan.compiler, plan.args);
        if (invocation.executable.empty()) {
            return false;
        }

        entries.push_back(CompileCommandEntry {
            .directory = context.build_dir,
            .command = invocation.display_command,
            .file = unit.file_path,
            .output = plan.output.is_absolute() ? plan.output : context.build_dir / plan.output,
        });
    }

    return true;
}

auto write_compile_commands(const fs::path& output_path, std::span<const CompileCommandEntry> entries) -> bool {
    if (!ensure_parent_directory(output_path)) {
        return false;
    }

    std::ofstream file { output_path };
    if (!file) {
        std::println("Error: failed to write '{}'", output_path.string());
        return false;
    }

    file << "[\n";
    for (std::size_t index = 0; index < entries.size(); ++index) {
        const auto& entry = entries[index];
        file << "  {\n";
        file << "    \"directory\": \"" << json_escape(fs::absolute(entry.directory).string()) << "\",\n";
        file << "    \"command\": \"" << json_escape(entry.command) << "\",\n";
        file << "    \"file\": \"" << json_escape(fs::absolute(entry.file).string()) << "\",\n";
        file << "    \"output\": \"" << json_escape(fs::absolute(entry.output).string()) << "\"\n";
        file << "  }" << (index + 1 == entries.size() ? "\n" : ",\n");
    }
    file << "]\n";

    if (!file) {
        std::println("Error: failed to write '{}'", output_path.string());
        return false;
    }

    std::println("wrote {}", output_path.string());
    return true;
}

auto compile_unit(Context& context, std::size_t unit_index) -> bool {
    const auto& unit = context.compile_units[unit_index];
    const auto extension = unit.file_path.extension().string();
    auto unit_object_path = object_path(context, unit.file_path);
    if (!ensure_parent_directory(unit_object_path)) {
        return false;
    }

    if (is_module_interface_extension(extension) && !unit.declares_module()) {
        std::println("Error: '{}' uses a module interface extension but does not declare a module unit", unit.file_name);
        return false;
    }

    const auto plan = source_compile_plan_for_unit(context, unit_index);
    auto inputs = compile_unit_inputs(context, unit);
    const bool precompile = context.compiler == Compiler::Clang && unit.is_importable_module_unit();
    auto outputs = precompile ? std::vector<fs::path> { plan.output } : compile_unit_outputs(context, unit, plan.output);
    outputs.push_back(plan.depfile);
    if (!execute_incremental_command(context, plan.compiler, plan.args, outputs, inputs,
            precompile ? unit.file_name + " module" : unit.file_name, plan.depfile)) {
        return false;
    }
    if (!precompile) {
        return true;
    }

    std::vector<std::string> object_args {
        context.cpp_standard,
        context.cpp_flags,
    };
    append_user_compile_args(object_args, context);

    append_dependency_clang_module_references(object_args, context);
    append_previous_clang_module_references(object_args, context, unit_index);

    object_args.push_back(std::string { "-c" });
    object_args.push_back(plan.output.generic_string());
    object_args.push_back(std::string { "-o" });
    object_args.push_back(path_arg(unit_object_path));

    inputs.push_back(plan.output);
    std::vector<fs::path> object_outputs { unit_object_path };
    return execute_incremental_command(
        context, context.cpp_c, object_args, object_outputs, inputs, unit.file_name + " object");
}

auto compile_unit_indices(Context& context, std::span<const std::size_t> unit_indices) -> bool {
    std::vector<std::future<bool>> pending;
    pending.reserve(std::min(context.jobs, unit_indices.size()));

    auto wait_for_oldest_job = [&]() -> bool {
        auto result = pending.front().get();
        pending.erase(std::begin(pending));
        return result;
    };

    bool success = true;
    for (const auto unit_index : unit_indices) {
        if (!success) {
            break;
        }

        pending.push_back(std::async(std::launch::async, [&context, unit_index] {
            return compile_unit(context, unit_index);
        }));
        if (pending.size() >= context.jobs && !wait_for_oldest_job()) {
            success = false;
        }
    }

    while (!pending.empty()) {
        if (!wait_for_oldest_job()) {
            success = false;
        }
    }

    return success;
}

auto importable_module_unit_levels(const Context& context) -> std::vector<std::vector<std::size_t>> {
    std::unordered_map<std::string, std::size_t> importable_module_to_unit;
    for (std::size_t unit_index = 0; unit_index < context.compile_units.size(); ++unit_index) {
        const auto& unit = context.compile_units[unit_index];
        if (unit.is_importable_module_unit()) {
            importable_module_to_unit[unit.module_name] = unit_index;
        }
    }

    std::unordered_map<std::size_t, std::size_t> unit_to_level;
    std::vector<std::vector<std::size_t>> levels;
    for (std::size_t unit_index = 0; unit_index < context.compile_units.size(); ++unit_index) {
        const auto& unit = context.compile_units[unit_index];
        if (!unit.is_importable_module_unit()) {
            continue;
        }

        std::size_t level = 0;
        for (const auto& imported_module : unit.module_imports) {
            auto dependency = importable_module_to_unit.find(imported_module);
            if (dependency == std::end(importable_module_to_unit)) {
                continue;
            }

            if (auto dependency_level = unit_to_level.find(dependency->second);
                dependency_level != std::end(unit_to_level)) {
                level = std::max(level, dependency_level->second + 1);
            }
        }

        if (levels.size() <= level) {
            levels.resize(level + 1);
        }
        levels[level].push_back(unit_index);
        unit_to_level[unit_index] = level;
    }

    return levels;
}

auto object_only_unit_indices(const Context& context) -> std::vector<std::size_t> {
    std::vector<std::size_t> unit_indices;
    unit_indices.reserve(context.compile_units.size());
    for (std::size_t unit_index = 0; unit_index < context.compile_units.size(); ++unit_index) {
        if (!context.compile_units[unit_index].is_importable_module_unit()) {
            unit_indices.push_back(unit_index);
        }
    }
    return unit_indices;
}

auto compile_units(Context& context) -> bool {
    if (context.jobs <= 1 || context.dry_run) {
        for (std::size_t unit_index = 0; unit_index < context.compile_units.size(); ++unit_index) {
            if (!compile_unit(context, unit_index)) {
                return false;
            }
        }
        return true;
    }

    for (const auto& level : importable_module_unit_levels(context)) {
        if (!compile_unit_indices(context, level)) {
            return false;
        }
    }

    auto object_units = object_only_unit_indices(context);
    return compile_unit_indices(context, object_units);
}

auto build_command(Context& context, fs::path dir, bool rebuild = false) -> bool {
    if (!prepare_build_plan(context, dir)) {
        return false;
    }

    if (context.explain) {
        print_build_graph(context);
    }
    if (context.target == Target::HeaderOnly) {
        return true;
    }

    std::error_code build_dir_ec;
    fs::create_directories(context.build_dir, build_dir_ec);
    if (build_dir_ec) {
        std::println("Error: couldn't create '{}': {}", context.build_dir.string(), build_dir_ec.message());
        return false;
    }

    if (!load_build_state(context)) {
        return false;
    }
    if (rebuild) {
        context.build_state.signatures.clear();
    }

    if (!prepare_dependency_artifacts(context)) {
        return false;
    }

    ScopedCurrentPath current_path { context.build_dir };

    // build
    if (!prepare_std_module_imports(context)) {
        return false;
    }

    if (context.process_sys_imports) {

        if ((context.compiler == Compiler::Clang || context.compiler == Compiler::MSVC)
            && !context.import_sys_headers.empty()) {
            if (!fs::exists(".cache")) {
                fs::create_directory(".cache");
            }
        }

        for (const auto& header : context.import_sys_headers) {

            if (context.compiler == Compiler::GCC) {
                std::vector<std::string> args {
                    context.cpp_standard,
                    context.cpp_flags,
                };
                append_user_compile_args(args, context);
                args.push_back(std::string { "-xc++-system-header" });
                args.push_back(std::string { "-c" });
                args.push_back(header);

                if (!prepare_gcc_header_unit(context, header, args)) {
                    return false;
                }
            } else if (context.compiler == Compiler::Clang) {
                const auto output_path = clang_header_pcm_path(header);
                if (!ensure_parent_directory(output_path)) {
                    return false;
                }

                std::vector<std::string> args {
                    context.cpp_standard,
                    context.cpp_flags,
                };
                append_user_compile_args(args, context);
                args.push_back(std::string { "-xc++-system-header --precompile" });
                args.push_back(path_arg(header));
                args.push_back(std::string { "-o" });
                args.push_back(path_arg(output_path));
                std::array outputs { output_path };
                std::array<fs::path, 0> inputs {};

                if (!execute_incremental_command(
                        context, context.cpp_c, args, outputs, inputs, std::string { "header unit <" } + header + ">")) {
                    return false;
                }
            } else if (context.compiler == Compiler::MSVC) {
                auto ifc_path = msvc_header_ifc_path(header);
                auto obj_path = msvc_header_object_path(header);

                if (!ifc_path.parent_path().empty()) {
                    fs::create_directories(ifc_path.parent_path());
                }

                std::vector<std::string> args {
                    context.cpp_standard,
                    context.cpp_flags,
                };
                append_user_compile_args(args, context);
                args.push_back(std::string { "/c" });
                args.push_back(std::string { "/exportHeader" });
                args.push_back(std::string { "/headerName:angle" });
                args.push_back(header);
                args.push_back(std::string { "/ifcOutput" });
                args.push_back(ifc_path.string());
                args.push_back(std::string { "/Fo" } + obj_path.string());
                const auto depfile = compile_depfile_path(obj_path);
                args.push_back("/sourceDependencies");
                args.push_back(path_arg(depfile));
                std::array outputs { ifc_path, obj_path, depfile };
                std::array<fs::path, 0> inputs {};

                if (!execute_incremental_command(
                        context, context.cpp_c, args, outputs, inputs, std::string { "header unit <" } + header + ">", depfile)) {
                    return false;
                }
            }
        }
    }

    if (!compile_units(context)) {
        return false;
    }

    // link
    std::vector<std::string> link_entries;
    std::vector<fs::path> link_input_paths;
    for (const auto& unit : context.compile_units) {
        auto path = object_path(context, unit.file_path);
        link_entries.push_back(path_arg(path));
        link_input_paths.push_back(path);
    }

    if (context.compiler == Compiler::MSVC) {
        for (const auto& header : context.import_sys_headers) {
            auto path = msvc_header_object_path(header);
            link_entries.push_back(path_arg(path));
            link_input_paths.push_back(path);
        }

        for (const auto& module_name : context.import_std_modules) {
            auto path = std_module_object_path(module_name);
            link_entries.push_back(path_arg(path));
            link_input_paths.push_back(path);
        }
    }

    if (context.target != Target::Lib) {
        for (const auto& dependency_link_input : context.dependency_link_inputs) {
            link_entries.push_back(path_arg(dependency_link_input));
            link_input_paths.push_back(dependency_link_input);
        }
    }

    if (!ensure_parent_directory(fs::path { context.output_name })) {
        return false;
    }

    std::vector<std::string> link_args;
    std::string link_command = context.cpp_c;
    fs::path temporary_archive;

    if (context.target == Target::Lib) {
        if (context.compiler == Compiler::MSVC) {
            link_command = "lib";
            link_args.push_back("/nologo");
            link_args.push_back(std::string { "/OUT:" } + context.output_name);
            link_args.insert(std::end(link_args), std::cbegin(link_entries), std::cend(link_entries));
        } else {
            link_command = "ar";
            link_args.push_back("rcs");
            temporary_archive = context.output_name + ".bspm-tmp";
            link_args.push_back(path_arg(temporary_archive));
            link_args.insert(std::end(link_args), std::cbegin(link_entries), std::cend(link_entries));
        }
    } else {
        if (context.target == Target::Shared) {
            if (context.compiler == Compiler::MSVC) {
                link_args.push_back("/LD");
            } else {
                link_args.push_back("-shared");
#if defined(_WIN32) || defined(_WIN64)
                if (context.compiler == Compiler::Clang) {
                    link_args.push_back(std::string { "-Wl,/implib:" }
                        + shared_import_library_name(context.output_name, context.compiler).generic_string());
                }
#endif
            }
        }

        link_args.insert(std::end(link_args), std::cbegin(link_entries), std::cend(link_entries));
        if (!context.ld_flags.empty()) {
            link_args.push_back(context.ld_flags);
        }
        append_user_link_args(link_args, context);

        if (context.compiler == Compiler::MSVC) {
            link_args.push_back(std::string { "/Fe" } + context.output_name);
        } else {
            link_args.push_back("-o");
            link_args.push_back(context.output_name);
        }
    }

    auto outputs = link_outputs(context);
    if (!execute_incremental_command(context, link_command, link_args, outputs, link_input_paths,
            context.output_name, {}, temporary_archive)) {
        return false;
    }

    return save_build_state(context);
}

static bool is_file_executable(const fs::path& path) {
#if defined(_WIN32) || defined(_WIN64)
    const auto extension = path.extension().string();
    return extension == ".exe" || extension == ".bat" || extension == ".cmd" || extension == ".com";
#else
    std::error_code ec;
    const auto permissions = fs::status(path, ec).permissions();
    return !ec && (permissions & fs::perms::owner_exec) != fs::perms::none;
#endif
}

static bool is_library_file(const fs::path& path) {
    const auto extension = path.extension().string();
    return extension == ".a" || extension == ".lib" || extension == ".so" || extension == ".dll"
        || extension == ".dylib";
}

static auto newest_folder_output(const fs::path& root, auto matches) -> fs::path {
    std::error_code ec;
    if (!fs::exists(root, ec)) {
        return {};
    }

    fs::path newest_path;
    fs::file_time_type newest_time {};

    for (fs::recursive_directory_iterator it { root, fs::directory_options::skip_permission_denied, ec }, end;
        !ec && it != end; it.increment(ec)) {
        std::error_code entry_ec;
        if (!it->is_regular_file(entry_ec) || !matches(it->path())) {
            continue;
        }

        auto modified_at = it->last_write_time(entry_ec);
        if (entry_ec) {
            continue;
        }

        if (newest_path.empty() || modified_at > newest_time) {
            newest_path = it->path();
            newest_time = modified_at;
        }
    }

    return newest_path;
}

static auto find_app_file(const Context& context) -> fs::path {
    const auto output_path = context.build_dir / context.output_name;
    std::error_code ec;
    if (fs::is_regular_file(output_path, ec) && is_file_executable(output_path)) {
        return output_path;
    }

    // A build may override the compiler or mode. Keep the whole output path
    // relative to each profile so a namesake in another subdirectory cannot win.
    const auto build_root = context.build_dir.parent_path();
    fs::path newest_path;
    fs::file_time_type newest_time {};
    for (const auto* compiler : { GCCCompilerTag, ClangCompilerTag, MSVCCompilerTag }) {
        for (const auto* mode : { "debug", "release" }) {
            const auto candidate = build_root / std::format("{}-{}", compiler, mode) / context.output_name;
            if (!fs::is_regular_file(candidate, ec) || !is_file_executable(candidate)) {
                continue;
            }
            const auto modified_at = fs::last_write_time(candidate, ec);
            if (!ec && (newest_path.empty() || modified_at > newest_time)) {
                newest_path = candidate;
                newest_time = modified_at;
            }
        }
    }
    return newest_path;
}

auto run_command(Context& context, fs::path dir, std::string_view target_name = {}) -> bool {
    dir = !dir.empty() ? dir : ".";

    auto search_path = fs::absolute(dir);
    if (!fs::exists(search_path) || !fs::is_directory(search_path)) {
        std::println("Error: '{}' not exists!", search_path.string());
        return false;
    }

    configure_target_paths(context, search_path);

    if (target_is_library(context)) {
        std::println("Error: '{}' produces a library, not a runnable executable", dir.string());
        return false;
    }

    auto app_file = find_app_file(context);
    const auto build_root = context.build_dir.parent_path();
    if (app_file.empty() && target_name.empty()) {
        // Plain folders have no configuration recording the output chosen with -o.
        app_file = newest_folder_output(build_root, is_file_executable);
    }
    if (app_file.empty()) {
        if (!target_name.empty()) {
            std::println("Error: executable '{}' for target '{}' not found. Run 'bspm build {}'.",
                context.output_name, target_name, quote_arg(target_name));
        } else if (!newest_folder_output(build_root, is_library_file).empty()) {
            std::println("Error: '{}' produces a library, not a runnable executable", dir.string());
        } else {
            std::println("Error: couldn't run from '{}'", dir.string());
        }
        return false;
    }

    if (context.verbose) {
        std::println("{} running '{}'", context.name, app_file.string());
        std::fflush(stdout);
    }

    auto display_command = quote_arg(app_file.string());
    if (context.verbose) {
        std::println("command: {}", display_command);
    }

    const int status = spawn_process(app_file.string(), {});
    if (status != 0) {
        std::println("Error: command failed with status {}", status);
        return false;
    }

    return true;
}

auto clean_command(Context& context, fs::path dir) -> bool {
    if (context.target == Target::HeaderOnly) {
        return true;
    }
    dir = !dir.empty() ? dir : ".";

    auto search_path = fs::absolute(dir);
    if (!fs::exists(search_path) || !fs::is_directory(search_path)) {
        std::println("Error: '{}' not exists!", search_path.string());
        return false;
    }

    configure_target_paths(context, search_path);

    const auto build_root = context.source_dir / "build";
    const auto selected = context.build_dir.parent_path();
    const bool shared = !context.target_subdir.empty();
    std::error_code ec;
    const auto root_type = fs::symlink_status(build_root, ec).type();
    if (root_type == fs::file_type::not_found) {
        return true;
    }
    // A shared target owns one direct child. Never follow a build/ symlink to delete it.
    const bool expected = shared
        ? root_type == fs::file_type::directory && selected.parent_path() == build_root
            && selected.filename() == context.target_subdir
        : selected == build_root;
    if (!expected || ec) {
        std::println("Error: refusing to remove unexpected build directory '{}'", selected.string());
        return false;
    }

    const auto removed = fs::remove_all(selected, ec);
    if (ec) {
        std::println("Error: couldn't remove '{}': {}", selected.string(), ec.message());
        return false;
    }
    if (removed && context.verbose) {
        std::println("remove entry: {}", selected.string());
    }
    if (shared && removed && fs::is_empty(build_root, ec)) {
        fs::remove(build_root, ec);
    }

    return true;
}

auto project_name_for(const fs::path& dir) -> std::string {
    auto normalized_dir = fs::absolute(dir).lexically_normal();
    if (normalized_dir.filename().empty()) {
        normalized_dir = normalized_dir.parent_path();
    }
    const auto project_name = normalized_dir.filename().string();
    return project_name.empty() ? "app" : project_name;
}

auto default_package_name(const fs::path& dir) -> std::string {
    auto name = project_name_for(dir);
    for (auto& ch : name) {
        if (!std::isalnum(static_cast<unsigned char>(ch)) && ch != '-' && ch != '_' && ch != '.') {
            ch = '-';
        }
    }
    return name;
}

auto default_manifest(const fs::path& dir) -> std::string {
    return std::format("format 1\npackage {}\nversion 0.1.0\n", default_package_name(dir));
}

auto init_command(Context& context, fs::path dir) -> bool {
    if (!fs::exists(dir)) {
        fs::create_directories(dir);
    }

    const auto manifest = dir / ManifestFileName;
    if (!fs::exists(manifest)) {
        std::ofstream file { manifest };
        file << default_manifest(dir);
        file.close();
        if (!file) {
            std::println("Error: couldn't create '{}'", manifest.string());
            return false;
        }
    }

    // Keep generated target and package caches out of source control.
    {
        const fs::path fullpath = dir / ".gitignore";
        if (!fs::exists(fullpath)) {
            std::ofstream f { fullpath };
            if (f.good()) {
                f << "build/\n.bspm/\n";
            }
        }
    }

    if (context.project_init) {
        const auto project_name = default_package_name(dir);

        fs::path config_path = dir / "bspm.build";
        if (!fs::exists(config_path)) {
            std::ofstream f { config_path };
            if (f.good()) {
                f << "project " << project_name << "\n";
                f << "default app\n\n";
                f << "target app app --bin -o " << project_name << "\n";
                f.close();
            }
        }

        fs::create_directories(dir / "app");
        constexpr char main_file[] = "main.cpp";
        fs::path fullpath = dir / "app" / main_file;

        if (!fs::exists(fullpath)) {
            std::ofstream f { fullpath };
            if (f.good()) {
                f.write(DefaultMain, sizeof(DefaultMain) - 1);
                f.close();
            }
        }

        if (!fs::exists(fullpath)) {
            std::println("Error: couldn't create '{}'", fullpath.string());
        }

        return fs::exists(fullpath);
    }

    if (context.target == Target::Bin) {
        constexpr char main_file[] = "main.cpp";
        fs::path fullpath = dir / main_file;

        if (!fs::exists(fullpath)) {
            std::ofstream f { fullpath };
            if (f.good()) {
                f.write(DefaultMain, sizeof(DefaultMain) - 1);
                f.close();
            }
        }

        if (!fs::exists(fullpath)) {
            std::println("Error: couldn't create '{}'", fullpath.string());
        }
    }
    return true;
}

struct InitConfiguration {
    int32_t argc { 0 };
    int32_t index { 0 };
    char** argv { nullptr };
};

static auto check_option(std::span<const std::string_view> opts, std::string_view opt) -> bool {
    for (auto o : opts) {
        if (o == opt) {
            return true;
        }
    }

    return false;
}

auto parse_jobs_count(std::string_view value, std::size_t& jobs) -> bool {
    uint64_t parsed = 0;
    const auto* begin = value.data();
    const auto* end = value.data() + value.size();
    auto [ptr, ec] = std::from_chars(begin, end, parsed);
    if (ec != std::errc {} || ptr != end || parsed == 0) {
        return false;
    }

    jobs = static_cast<std::size_t>(parsed);
    return true;
}

auto init_gcc_compiler(Context& context) -> void {
    context.compiler = Compiler::GCC;
    context.cpp_c = GPPCompilerTag;
    context.cc = GCCCompilerTag;
    context.cpp_standard = "-std=c++23";
    context.cpp_flags.clear();
    context.ld_flags = "-lstdc++exp";
    context.object_extension = ".o";
    context.process_sys_imports = true;
}

auto init_clang_compiler(Context& context) -> void {
    context.compiler = Compiler::Clang;
    context.cc = "clang";
    context.cpp_c = "clang++";
    context.cpp_standard = "-std=c++23";
    context.cpp_flags = "-fmodules";
    context.ld_flags.clear();
    context.object_extension = ".o";
    context.process_sys_imports = true;
}

auto init_msvc_compiler(Context& context) -> void {
    context.compiler = Compiler::MSVC;
    context.cc = CLCompilerTag;
    context.cpp_c = CLCompilerTag;
    context.cpp_standard = "/std:c++latest";
    context.cpp_flags = "/EHsc /nologo";
    context.ld_flags.clear();
    context.object_extension = ".obj";
    if (!std::getenv("VSCMD_VER") || find_executable_on_path("cl.exe").empty()) {
        context.msvc_dev_cmd = find_vs_dev_cmd();
    }
    context.process_sys_imports = true;
}

auto compiler_build_name(const Context& context) -> std::string_view {
    switch (context.compiler) {
    case Compiler::GCC:
        return "gcc";
    case Compiler::Clang:
        return "clang";
    case Compiler::MSVC:
        return "msvc";
    }

    return "unknown";
}

auto build_mode_name(const Context& context) -> std::string_view {
    return context.debug ? "debug" : "release";
}

auto configure_target_paths(Context& context, const fs::path& source_dir) -> void {
    context.source_dir = fs::absolute(source_dir);
    auto root = context.source_dir / "build";
    if (!context.target_subdir.empty()) {
        root /= context.target_subdir;
    }
    context.build_dir = !context.package_output.empty() ? context.package_output : root
        / (std::string { compiler_build_name(context) } + "-" + std::string { build_mode_name(context) });
}

auto append_profile_flags(Context& context) -> void {
    std::string flags;
    if (context.compiler == Compiler::MSVC) {
        flags = context.debug ? " /Zi /FS" : " /O2 /DNDEBUG";
    } else {
        flags = context.debug ? " -g" : " -O2 -DNDEBUG";
#if !defined(_WIN32) && !defined(_WIN64)
        if (context.target == Target::Shared) {
            flags += " -fPIC";
        }
#endif
    }
    context.c_flags = context.compiler == Compiler::MSVC ? "/nologo" + flags : flags;
    context.cpp_flags += flags;
}

auto output_has_library_prefix(const fs::path& path) -> bool {
    return path.filename().string().starts_with("lib");
}

auto prefix_output_filename(fs::path path, std::string_view prefix) -> fs::path {
    auto filename = path.filename().string();
    path.replace_filename(std::string { prefix } + filename);
    return path;
}

auto normalize_output_name(Context& context) -> void {
    if (!context.output_name_configured && target_is_library(context)) {
        context.output_name = "a";
    }

    fs::path output_path { context.output_name };
    const bool has_extension = !output_path.extension().empty();

    if (context.target == Target::Bin) {
#if defined(_WIN32) || defined(_WIN64)
        if (!has_extension) {
            context.output_name += ".exe";
        }
#endif
        return;
    }

    if (context.target == Target::Lib) {
        if (context.compiler == Compiler::MSVC) {
            if (!has_extension) {
                context.output_name += ".lib";
            }
            return;
        }

        if (!has_extension && !output_has_library_prefix(output_path)) {
            output_path = prefix_output_filename(output_path, "lib");
        }
        if (!has_extension) {
            output_path += ".a";
        }
        context.output_name = output_path.string();
        return;
    }

    if (context.target == Target::Shared) {
#if defined(_WIN32) || defined(_WIN64)
        if (!has_extension) {
            context.output_name += ".dll";
        }
#else
        if (!has_extension && !output_has_library_prefix(output_path)) {
            output_path = prefix_output_filename(output_path, "lib");
        }
        if (!has_extension) {
            output_path += ".so";
        }
        context.output_name = output_path.string();
#endif
    }
}

auto is_option_argument(std::string_view argument) -> bool {
    return !argument.empty() && argument.front() == '-';
}

auto config_continuation_position(std::string_view line) -> std::size_t {
    bool in_quotes = false;
    bool escaped = false;
    bool token_started = false;
    std::size_t content_end = line.size();

    for (std::size_t index = 0; index < line.size(); ++index) {
        const char ch = line[index];
        if (escaped) {
            escaped = false;
            continue;
        }
        if (in_quotes && ch == '\\') {
            escaped = true;
            continue;
        }
        if (ch == '"') {
            in_quotes = !in_quotes;
            token_started = true;
            continue;
        }
        if (!in_quotes && ch == '#' && !token_started) {
            content_end = index;
            break;
        }
        if (!in_quotes && std::isspace(static_cast<unsigned char>(ch))) {
            token_started = false;
        } else {
            token_started = true;
        }
    }

    while (content_end > 0 && std::isspace(static_cast<unsigned char>(line[content_end - 1]))) {
        --content_end;
    }
    if (!in_quotes && content_end > 0 && line[content_end - 1] == '\\') {
        return content_end - 1;
    }
    return std::string_view::npos;
}

auto tokenize_config_line(std::string_view line, std::size_t line_number, std::string_view filename, bool& ok)
    -> std::vector<std::string> {
    std::vector<std::string> tokens;
    if (line_number == 1 && line.starts_with("\xEF\xBB\xBF")) {
        line.remove_prefix(3);
    }
    std::string token;
    bool in_quotes = false;
    bool escaped = false;

    for (char ch : line) {
        if (escaped) {
            token.push_back(ch);
            escaped = false;
            continue;
        }

        if (in_quotes && ch == '\\') {
            escaped = true;
            continue;
        }

        if (ch == '"') {
            in_quotes = !in_quotes;
            continue;
        }

        if (!in_quotes && ch == '#' && token.empty()) {
            break;
        }

        if (!in_quotes && std::isspace(static_cast<unsigned char>(ch))) {
            if (!token.empty()) {
                tokens.push_back(std::move(token));
                token.clear();
            }
            continue;
        }

        token.push_back(ch);
    }

    if (escaped || in_quotes) {
        std::println("Error: invalid quoted string in {} line {}", filename, line_number);
        ok = false;
        return {};
    }

    if (!token.empty()) {
        tokens.push_back(std::move(token));
    }

    return tokens;
}

auto host_platform() -> std::string_view {
#if defined(_WIN32)
    return "windows";
#elif defined(__linux__)
    return "linux";
#else
    return {};
#endif
}

// List options stop at any flag, including unknown ones. Raw compiler and linker flags take one argument.
auto take_option_values(const auto& args, std::size_t& idx) {
    const auto first = idx + 1;
    while (idx + 1 < args.size() && !args[idx + 1].empty() && !is_option_argument(args[idx + 1])) {
        ++idx;
    }
    return std::span { args }.subspan(first, idx + 1 - first);
}

auto apply_build_options(Context& context, std::span<const std::string_view> opts, std::string_view source) -> bool {
    for (std::size_t idx = 0; idx < opts.size(); ++idx) {
        const auto opt = opts[idx];

        if (opt == VerboseOptTag) {
            context.verbose = true;
            continue;
        }

        if ((opt == LockedOptTag || opt == OfflineOptTag) && source == "command line") {
            continue;
        }
        if (opt == TestOptTag && source == "target options") {
            if (context.test) {
                std::println("Error: duplicate --test in {}", source);
                return false;
            }
            context.test = true;
            continue;
        }
        if ((opt == PublicLinkLibOptTag || opt == PlatformDefineOptTag) && source == "target options") {
            const auto values = take_option_values(opts, idx);
            if (values.size() < 2) {
                std::println("Error: '{}' requires a platform and at least one value", opt);
                return false;
            }
            const auto platform = values.front();
            if (platform != "windows" && platform != "linux") {
                std::println("Error: unknown platform '{}' for '{}', expected windows or linux", platform, opt);
                return false;
            }
            for (const auto value : values.subspan(1)) {
                if (opt == PublicLinkLibOptTag) {
                    if (value.empty() || value.front() == '.' || value.ends_with(".lib")
                        || !std::ranges::all_of(value, [](unsigned char ch) {
                            return std::isalnum(ch) || ch == '_' || ch == '-' || ch == '+' || ch == '.';
                        })) {
                        std::println("Error: '{}' expects a bare library name, got '{}'", opt, value);
                        return false;
                    }
                    auto& libraries = context.public_flags.libraries;
                    if (platform == host_platform() && std::ranges::find(libraries, value) == libraries.end()) {
                        libraries.emplace_back(value);
                    }
                } else {
                    const auto name = value.substr(0, value.find('='));
                    if (name.empty() || std::isdigit(static_cast<unsigned char>(name.front()))
                        || !std::ranges::all_of(name, [](unsigned char ch) { return std::isalnum(ch) || ch == '_'; })) {
                        std::println("Error: invalid macro name '{}' for '{}'", name, opt);
                        return false;
                    }
                    if (platform == host_platform()) {
                        context.defines.emplace_back(value);
                    }
                }
            }
            continue;
        }
        const bool header_only = opt == HeaderOnlyOptTag && source == "target options";
        if (!header_only && !check_option(BuildOpts, opt)) {
            std::println("Error: Invalid option '{}' in {}", opt, source);
            return false;
        }

        if (opt == BinaryOptTag || opt == LibraryOptTag || opt == SharedOptTag || header_only) {
            if (context.target == Target::HeaderOnly || (header_only && context.target_configured)) {
                std::println("Error: --header-only cannot be combined with another target kind");
                return false;
            }
            if (header_only) {
                context.target = Target::HeaderOnly;
            } else if (opt == LibraryOptTag) {
                context.target = Target::Lib;
            } else if (opt == SharedOptTag) {
                context.target = Target::Shared;
            } else {
                context.target = Target::Bin;
            }
            context.target_configured = true;
        } else if (opt == DebugOptTag) {
            context.debug = true;
        } else if (opt == ReleaseOptTag) {
            context.debug = false;
        } else if (opt == DryRunOptTag) {
            context.dry_run = true;
        } else if (opt == ExplainOptTag) {
            context.explain = true;
        } else if (opt == CompilerOptTag) {
            if (idx + 1 >= opts.size() || is_option_argument(opts[idx + 1])) {
                std::println("Error: Invalid option '{}' in {}, option didn't have parameter", opt, source);
                return false;
            }

            const auto compiler = opts[++idx];
            if (compiler == GPPCompilerTag || compiler == GCCCompilerTag) {
                init_gcc_compiler(context);
            } else if (compiler == ClangPPCompilerTag || compiler == ClangCompilerTag) {
                init_clang_compiler(context);
            } else if (compiler == MSVCCompilerTag || compiler == CLCompilerTag || compiler == CLExeCompilerTag) {
                init_msvc_compiler(context);
            } else {
                std::println("Error: Unknown compiler parameter {} in {}", compiler, source);
                return false;
            }
        } else if (opt == OutputOptTag || opt == LongOutputOptTag) {
            if (idx + 1 >= opts.size() || is_option_argument(opts[idx + 1])) {
                std::println("Error: Invalid option '{}' in {}, option didn't have parameter", opt, source);
                return false;
            }

            context.output_name = opts[++idx];
            context.output_name_configured = true;
        } else if (opt == JobsOptTag || opt == LongJobsOptTag) {
            if (idx + 1 >= opts.size() || is_option_argument(opts[idx + 1])) {
                std::println("Error: Invalid option '{}' in {}, option didn't have parameter", opt, source);
                return false;
            }

            std::size_t jobs = 1;
            const auto value = opts[++idx];
            if (!parse_jobs_count(value, jobs)) {
                std::println("Error: Invalid jobs count '{}' in {}", value, source);
                return false;
            }
            context.jobs = jobs;
        } else if (opt == CxxFlagOptTag || opt == LdFlagOptTag || opt == CompileFlagOptTag
            || opt == LinkFlagOptTag || opt == PublicCompileFlagOptTag || opt == PublicLinkFlagOptTag) {
            if (idx + 1 >= opts.size()) {
                std::println("Error: Invalid option '{}' in {}, option didn't have parameter", opt, source);
                return false;
            }

            const auto value = opts[++idx];
            if (opt == CxxFlagOptTag || opt == CompileFlagOptTag) {
                context.user_cxx_flags.emplace_back(value);
            } else if (opt == PublicCompileFlagOptTag) {
                context.public_flags.compile.emplace_back(value);
            } else if (opt == PublicLinkFlagOptTag) {
                context.public_flags.link.emplace_back(value);
            } else if (opt == LdFlagOptTag || opt == LinkFlagOptTag) {
                context.user_ld_flags.emplace_back(value);
            }
        } else if (opt == DefineOptTag || opt == IncludeOptTag || opt == PublicIncludeOptTag
            || opt == SourceOptTag || opt == ExcludeOptTag) {
            const auto values = take_option_values(opts, idx);
            if (values.empty()) {
                std::println("Error: '{}' requires at least one value in {}", opt, source);
                return false;
            }
            for (const auto value : values) {
                if (opt == DefineOptTag) {
                    context.defines.emplace_back(value);
                } else if (opt == IncludeOptTag || opt == PublicIncludeOptTag) {
                    context.include_dirs.emplace_back(value);
                    if (opt == PublicIncludeOptTag) {
                        context.public_include_dirs.emplace_back(value);
                    }
                } else if (opt == SourceOptTag) {
                    context.source_filters.emplace_back(value);
                } else {
                    context.exclude_filters.emplace_back(value);
                }
            }
        }
    }

    if (context.target == Target::HeaderOnly && (context.output_name_configured
            || !context.source_filters.empty() || !context.exclude_filters.empty())) {
        std::println("Error: --header-only does not accept output names, --source or --exclude");
        return false;
    }
    return true;
}

auto finalize_build_context(Context& context) -> void {
    if (context.target == Target::HeaderOnly) {
        context.output_name.clear();
        return;
    }
    append_profile_flags(context);
    normalize_output_name(context);
}

auto parse_project_config(const fs::path& config_path, ProjectConfig& project, const fs::path& package_root = {}) -> bool {
    std::ifstream file { config_path };
    if (!file) {
        std::println("Error: failed to open '{}'", config_path.string());
        return false;
    }

    project.root = config_path.parent_path();
    const auto filename = config_path.filename().string();

    std::string line;
    std::size_t line_number = 0;
    while (std::getline(file, line)) {
        ++line_number;
        const auto logical_line_number = line_number;
        for (auto continuation = config_continuation_position(line); continuation != std::string_view::npos;
            continuation = config_continuation_position(line)) {
            line.erase(continuation);
            std::string continued_line;
            if (!std::getline(file, continued_line)) {
                std::println("Error: {} line {} ends with a continuation", filename, logical_line_number);
                return false;
            }
            ++line_number;
            line.push_back(' ');
            line += continued_line;
        }

        bool ok = true;
        auto tokens = tokenize_config_line(line, logical_line_number, filename, ok);
        if (!ok) {
            return false;
        }
        if (tokens.empty()) {
            continue;
        }

        if (tokens[0] == "project") {
            if (tokens.size() != 2) {
                std::println("Error: {} line {} expects 'project <name>'", filename, logical_line_number);
                return false;
            }
            project.name = tokens[1];
            continue;
        }

        if (tokens[0] == "default") {
            if (tokens.size() != 2) {
                std::println("Error: {} line {} expects 'default <target>'", filename, logical_line_number);
                return false;
            }
            project.default_target = tokens[1];
            continue;
        }

        if (tokens[0] == "common") {
            if (tokens.size() < 2) {
                std::println("Error: {} line {} expects 'common [options]'", filename, logical_line_number);
                return false;
            }

            project.common_build_options.insert(std::end(project.common_build_options), std::next(std::begin(tokens)),
                std::end(tokens));
            continue;
        }

        if (tokens[0] != "target") {
            std::println("Error: unknown {} directive '{}' on line {}", filename, tokens[0], logical_line_number);
            return false;
        }

        if (tokens.size() < 3) {
            std::println("Error: {} line {} expects 'target <name> <path> [options]'", filename, logical_line_number);
            return false;
        }

        TargetConfig target;
        target.name = tokens[1];
        target.path = tokens[2];

        for (std::size_t idx = 3; idx < tokens.size(); ++idx) {
            if (tokens[idx] == DependsOptTag) {
                const auto values = take_option_values(tokens, idx);
                if (values.empty()) {
                    std::println("Error: '{}' requires at least one dependency in '{}' on line {}",
                        DependsOptTag, config_path.string(), logical_line_number);
                    return false;
                }
                target.dependencies.insert(target.dependencies.end(), values.begin(), values.end());
                continue;
            }

            target.build_options.push_back(tokens[idx]);
        }

        if (std::any_of(project.targets.begin(), project.targets.end(),
                [&](const auto& existing) { return existing.name == target.name; })) {
            std::println("Error: target '{}' is defined more than once", target.name);
            return false;
        }

        project.targets.push_back(std::move(target));
    }

    for (auto& target : project.targets) {
        target.common_build_options = project.common_build_options;
    }

    Context common_validation_context;
    auto common_option_views = build_option_views(project.common_build_options);
    if (!apply_build_options(common_validation_context, common_option_views, "common options")) {
        std::println("Error: invalid common options in '{}'", config_path.string());
        return false;
    }

    for (auto& target : project.targets) {
        Context validation_context;
        auto target_views = build_option_views(target.build_options);
        if (!apply_build_options(validation_context, common_option_views, "common options")
            || !apply_build_options(validation_context, target_views, "target options")) {
            std::println("Error: invalid options for target '{}' in '{}'", target.name, config_path.string());
            return false;
        }
        target.test = validation_context.test;
        if (target.test && validation_context.target != Target::Bin) {
            std::println("Error: --test requires an executable target, got '{}'", target.name);
            return false;
        }
        if (validation_context.target == Target::HeaderOnly) {
            if (validation_context.public_include_dirs.empty()) {
                std::println("Error: --header-only target '{}' requires --public-include", target.name);
                return false;
            }
            if (!package_root.empty()
                && !check_header_directories(validation_context, package_root / target.path, package_root)) {
                return false;
            }
        }
    }

    if (project.targets.empty()) {
        std::println("Error: '{}' does not define any targets", config_path.string());
        return false;
    }

    if (project.default_target.empty() && project.targets.size() == 1) {
        project.default_target = project.targets.front().name;
    }

    if (!project.default_target.empty()) {
        const bool default_exists = std::any_of(project.targets.begin(), project.targets.end(),
            [&](const auto& target) { return target.name == project.default_target; });
        if (!default_exists) {
            std::println("Error: default target '{}' is not defined", project.default_target);
            return false;
        }
    }

    return true;
}

auto init_context(Context& context, std::string_view command, const InitConfiguration& conf) -> bool {
#if defined(_WIN32) || defined(_WIN64)
    context.output_name = "a.exe";
#else
    context.output_name = "a.out";
#endif

    if (command == BuildTag || command == GraphTag || command == CompileCommandsTag) {
        std::vector<std::string_view> options;
        for (auto index = conf.index; conf.argv && index < conf.argc; ++index) {
            options.emplace_back(conf.argv[index]);
        }
        if (!apply_build_options(context, options, "command line")) {
            return false;
        }
        finalize_build_context(context);
        return true;
    }

    for (auto index = conf.index; conf.argv && index < conf.argc; ++index) {
        const std::string_view opt { conf.argv[index] };
        if (opt == VerboseOptTag) {
            context.verbose = true;
        } else if (command == InitTag && check_option(InitOpts, opt)) {
            context.project_init = opt == ProjectOptTag;
        } else {
            std::println("Error: Invalid option '{}' for {} command", opt, command);
            return false;
        }
    }

    return true;
}

auto find_target(const ProjectConfig& project, std::string_view name) -> const TargetConfig* {
    for (const auto& target : project.targets) {
        if (target.name == name) {
            return &target;
        }
    }

    return nullptr;
}

auto parse_nonnegative_number(std::string_view value, std::size_t& result) -> bool {
    if (value.empty()) {
        return false;
    }
    std::size_t parsed = 0;
    const auto* begin = value.data();
    const auto* end = value.data() + value.size();
    const auto [ptr, ec] = std::from_chars(begin, end, parsed);
    if (ec != std::errc {} || ptr != end) {
        return false;
    }
    result = parsed;
    return true;
}

auto split_package_version(
    std::string_view reference, std::string& version, std::size_t& revision, bool& has_revision) -> bool {
    const auto separator = reference.find('#');
    version = std::string { reference.substr(0, separator) };
    revision = 0;
    has_revision = separator != std::string_view::npos;
    if (version.empty()) {
        return false;
    }
    if (has_revision && !parse_nonnegative_number(reference.substr(separator + 1), revision)) {
        return false;
    }
    return true;
}

auto valid_package_name(std::string_view name) -> bool {
    if (name.empty() || name.front() == '/' || name.back() == '/') {
        return false;
    }

    std::size_t segment_start = 0;
    for (std::size_t index = 0; index <= name.size(); ++index) {
        if (index != name.size() && name[index] != '/') {
            const auto ch = static_cast<unsigned char>(name[index]);
            if (!std::isalnum(ch) && ch != '-' && ch != '_' && ch != '.') {
                return false;
            }
            continue;
        }

        const auto segment = name.substr(segment_start, index - segment_start);
        if (segment.empty() || segment == "." || segment == "..") {
            return false;
        }
        segment_start = index + 1;
    }
    return true;
}

struct SemanticVersion {
    // Compare decimal strings so very large version components cannot overflow.
    std::string major;
    std::string minor;
    std::string patch;
    std::vector<std::string> prerelease;
    std::string text;
};

auto valid_semantic_identifier(std::string_view identifier, bool prerelease) -> bool {
    if (identifier.empty()) {
        return false;
    }
    if (!std::all_of(identifier.begin(), identifier.end(), [](char value) {
        const auto ch = static_cast<unsigned char>(value);
        return std::isalnum(ch) || ch == '-';
    })) {
        return false;
    }
    return !prerelease || identifier.size() == 1 || identifier.front() != '0'
        || !std::all_of(identifier.begin(), identifier.end(), [](char value) {
               return std::isdigit(static_cast<unsigned char>(value)) != 0;
           });
}

auto parse_semantic_identifiers(
    std::string_view value, bool prerelease, std::vector<std::string>* identifiers = nullptr) -> bool {
    if (value.empty()) {
        return false;
    }
    std::size_t begin = 0;
    while (begin <= value.size()) {
        const auto end = value.find('.', begin);
        const auto identifier = value.substr(begin, end == std::string_view::npos ? value.size() - begin : end - begin);
        if (!valid_semantic_identifier(identifier, prerelease)) {
            return false;
        }
        if (identifiers) {
            identifiers->emplace_back(identifier);
        }
        if (end == std::string_view::npos) {
            break;
        }
        begin = end + 1;
    }
    return true;
}

auto parse_semantic_core_number(std::string_view value, std::string& number) -> bool {
    if (value.empty() || (value.size() > 1 && value.front() == '0')
        || value.find_first_not_of("0123456789") != std::string_view::npos) {
        return false;
    }
    number = value;
    return true;
}

auto parse_semantic_version(std::string_view value, SemanticVersion& version) -> bool {
    version = {};
    if (value.empty()) {
        return false;
    }

    const auto build_separator = value.find('+');
    if (build_separator != std::string_view::npos) {
        if (value.find('+', build_separator + 1) != std::string_view::npos
            || !parse_semantic_identifiers(value.substr(build_separator + 1), false)) {
            return false;
        }
    }
    const auto without_build = value.substr(0, build_separator);
    const auto prerelease_separator = without_build.find('-');
    const auto core = without_build.substr(0, prerelease_separator);
    if (prerelease_separator != std::string_view::npos
        && !parse_semantic_identifiers(without_build.substr(prerelease_separator + 1), true, &version.prerelease)) {
        return false;
    }

    const auto first_dot = core.find('.');
    const auto second_dot
        = first_dot == std::string_view::npos ? std::string_view::npos : core.find('.', first_dot + 1);
    if (first_dot == std::string_view::npos || second_dot == std::string_view::npos
        || core.find('.', second_dot + 1) != std::string_view::npos
        || !parse_semantic_core_number(core.substr(0, first_dot), version.major)
        || !parse_semantic_core_number(core.substr(first_dot + 1, second_dot - first_dot - 1), version.minor)
        || !parse_semantic_core_number(core.substr(second_dot + 1), version.patch)) {
        return false;
    }

    version.text = value;
    return true;
}

auto valid_package_version(std::string_view version) -> bool {
    SemanticVersion parsed;
    return parse_semantic_version(version, parsed);
}

auto numeric_identifier(std::string_view identifier) -> bool {
    return std::all_of(identifier.begin(), identifier.end(), [](char value) {
        return std::isdigit(static_cast<unsigned char>(value)) != 0;
    });
}

auto compare_numeric_identifiers(std::string_view left, std::string_view right) -> int {
    if (left.size() != right.size()) {
        return left.size() < right.size() ? -1 : 1;
    }
    if (left == right) {
        return 0;
    }
    return left < right ? -1 : 1;
}

auto compare_semantic_versions(const SemanticVersion& left, const SemanticVersion& right) -> int {
    for (const auto component : { &SemanticVersion::major, &SemanticVersion::minor, &SemanticVersion::patch }) {
        const auto comparison = compare_numeric_identifiers(left.*component, right.*component);
        if (comparison != 0) {
            return comparison;
        }
    }
    if (left.prerelease.empty() || right.prerelease.empty()) {
        if (left.prerelease.empty() == right.prerelease.empty()) {
            return 0;
        }
        return left.prerelease.empty() ? 1 : -1;
    }

    const auto common_size = std::min(left.prerelease.size(), right.prerelease.size());
    for (std::size_t index = 0; index < common_size; ++index) {
        const auto& lhs = left.prerelease[index];
        const auto& rhs = right.prerelease[index];
        if (lhs == rhs) {
            continue;
        }
        const bool lhs_numeric = numeric_identifier(lhs);
        const bool rhs_numeric = numeric_identifier(rhs);
        if (lhs_numeric && rhs_numeric) {
            return compare_numeric_identifiers(lhs, rhs);
        }
        if (lhs_numeric != rhs_numeric) {
            return lhs_numeric ? -1 : 1;
        }
        return lhs < rhs ? -1 : 1;
    }
    if (left.prerelease.size() == right.prerelease.size()) {
        return 0;
    }
    return left.prerelease.size() < right.prerelease.size() ? -1 : 1;
}

enum class VersionComparison { Equal, Less, LessEqual, Greater, GreaterEqual, Caret, Tilde };

struct VersionComparator {
    VersionComparison comparison { VersionComparison::Equal };
    SemanticVersion version;
    std::string exact_version;
    bool has_package_revision { false };
    std::size_t package_revision { 0 };
};

struct VersionConstraint {
    std::string text;
    std::vector<VersionComparator> comparators;
};

auto parse_version_constraint(std::string_view text, VersionConstraint& constraint) -> bool {
    constraint = {};
    constraint.text = text;
    if (text == "*") {
        // The normal prerelease filter still applies.
        return true;
    }
    constexpr std::string_view whitespace = " \t\r\n";
    while (true) {
        const auto start = text.find_first_not_of(whitespace);
        if (start == std::string_view::npos) {
            break;
        }
        text.remove_prefix(start);
        const auto end = text.find_first_of(" \t\r\n,");
        auto token = text.substr(0, end);
        text.remove_prefix(token.size());
        while (!text.empty() && whitespace.find(text.front()) != std::string_view::npos) {
            text.remove_prefix(1);
        }
        if (text.starts_with(',')) {
            text.remove_prefix(1);
            if (text.find_first_not_of(whitespace) == std::string_view::npos) {
                return false;
            }
        }

        VersionComparator comparator;
        if (token.starts_with(">=")) {
            comparator.comparison = VersionComparison::GreaterEqual;
            token.remove_prefix(2);
        } else if (token.starts_with("<=")) {
            comparator.comparison = VersionComparison::LessEqual;
            token.remove_prefix(2);
        } else if (token.starts_with('>')) {
            comparator.comparison = VersionComparison::Greater;
            token.remove_prefix(1);
        } else if (token.starts_with('<')) {
            comparator.comparison = VersionComparison::Less;
            token.remove_prefix(1);
        } else if (token.starts_with('=')) {
            token.remove_prefix(1);
        } else if (token.starts_with('^')) {
            comparator.comparison = VersionComparison::Caret;
            token.remove_prefix(1);
        } else if (token.starts_with('~')) {
            comparator.comparison = VersionComparison::Tilde;
            token.remove_prefix(1);
        }

        std::string version_text;
        bool has_revision = false;
        if (!split_package_version(token, version_text, comparator.package_revision, has_revision)
            || !parse_semantic_version(version_text, comparator.version)
            || (has_revision && comparator.comparison != VersionComparison::Equal)) {
            return false;
        }
        comparator.has_package_revision = has_revision;
        if (comparator.comparison == VersionComparison::Equal) {
            comparator.exact_version = version_text;
        }
        constraint.comparators.push_back(std::move(comparator));
    }
    return !constraint.comparators.empty();
}

auto version_constraint_matches(
    const VersionConstraint& constraint, const SemanticVersion& version, std::size_t package_revision) -> bool {
    if (!version.prerelease.empty()
        && std::none_of(constraint.comparators.begin(), constraint.comparators.end(), [&](const auto& comparator) {
               return !comparator.version.prerelease.empty() && comparator.version.major == version.major
                   && comparator.version.minor == version.minor && comparator.version.patch == version.patch;
           })) {
        return false;
    }

    return std::all_of(constraint.comparators.begin(), constraint.comparators.end(), [&](const auto& comparator) {
        const auto comparison = compare_semantic_versions(version, comparator.version);
        bool matches = false;
        switch (comparator.comparison) {
        case VersionComparison::Equal:
            matches = comparison == 0 && version.text == comparator.exact_version;
            break;
        case VersionComparison::Less:
            matches = comparison < 0;
            break;
        case VersionComparison::LessEqual:
            matches = comparison <= 0;
            break;
        case VersionComparison::Greater:
            matches = comparison > 0;
            break;
        case VersionComparison::GreaterEqual:
            matches = comparison >= 0;
            break;
        case VersionComparison::Caret:
        case VersionComparison::Tilde: {
            const auto& lower = comparator.version;
            const bool caret = comparator.comparison == VersionComparison::Caret;
            matches = comparison >= 0 && version.major == lower.major
                && ((caret && lower.major != "0") || version.minor == lower.minor)
                && (!caret || lower.major != "0" || lower.minor != "0" || version.patch == lower.patch);
            break;
        }
        }
        return matches && (!comparator.has_package_revision || comparator.package_revision == package_revision);
    });
}

auto join_version_constraint_tokens(const std::vector<std::string>& tokens, std::size_t begin) -> std::string {
    std::string constraint;
    for (std::size_t index = begin; index < tokens.size(); ++index) {
        if (!constraint.empty()) {
            constraint.push_back(' ');
        }
        constraint += tokens[index];
    }
    return constraint;
}

auto exact_package_reference(
    std::string_view reference, std::string& version, std::size_t& revision, bool& has_revision) -> bool {
    return split_package_version(reference, version, revision, has_revision) && valid_package_version(version);
}

auto valid_git_revision(std::string_view revision) -> bool {
    return revision.size() == 40 && std::all_of(revision.begin(), revision.end(), [](char value) {
        return std::isxdigit(static_cast<unsigned char>(value)) != 0;
    });
}

auto read_continued_config_line(std::istream& file, std::string& line, std::size_t& line_number,
    std::size_t& logical_line_number, std::string_view source, bool& ok) -> bool {
    ok = true;
    if (!std::getline(file, line)) {
        return false;
    }

    ++line_number;
    logical_line_number = line_number;
    for (auto continuation = config_continuation_position(line); continuation != std::string_view::npos;
        continuation = config_continuation_position(line)) {
        line.erase(continuation);
        std::string continued_line;
        if (!std::getline(file, continued_line)) {
            std::println("Error: {} line {} ends with a continuation", source, logical_line_number);
            ok = false;
            return true;
        }
        ++line_number;
        line.push_back(' ');
        line += continued_line;
    }
    return true;
}

auto append_requirement(std::vector<PackageRequirement>& requirements, const std::vector<std::string>& tokens,
    const fs::path& path, std::size_t line) -> bool {
    if (tokens.size() < 2 || !valid_package_name(tokens[1])) {
        std::println("Error: {}:{}: expected '{} <package> [constraint]'", path.string(), line, tokens[0]);
        return false;
    }
    if (std::any_of(requirements.begin(), requirements.end(), [&](const auto& r) { return r.name == tokens[1]; })) {
        std::println("Error: {}:{}: package '{}' is required more than once", path.string(), line, tokens[1]);
        return false;
    }
    auto text = join_version_constraint_tokens(tokens, 2);
    VersionConstraint constraint;
    if (!text.empty() && !parse_version_constraint(text, constraint)) {
        std::println("Error: {}:{}: invalid package constraint '{}' for '{}'", path.string(), line, text, tokens[1]);
        return false;
    }
    requirements.push_back({ tokens[1], std::move(text), tokens[0] == "dependency" });
    return true;
}

auto parse_project_manifest(const fs::path& path, DependenciesConfig& config) -> bool {
    bool format = false;
    std::ifstream file { path };
    if (!file) {
        std::println("Error: failed to open '{}'", path.string());
        return false;
    }

    std::string line;
    std::size_t line_number = 0;
    std::size_t logical_line_number = 0;
    bool line_ok = true;
    while (read_continued_config_line(
        file, line, line_number, logical_line_number, path.filename().string(), line_ok)) {
        if (!line_ok) {
            return false;
        }
        bool ok = true;
        const auto tokens = tokenize_config_line(line, logical_line_number, "bspm.manifest", ok);
        if (!ok) {
            return false;
        }
        if (tokens.empty()) {
            continue;
        }

        if (!format) {
            if (tokens.size() != 2 || tokens[0] != "format" || tokens[1] != "1") {
                std::println("Error: {}:{}: expected 'format 1' first", path.string(), logical_line_number);
                return false;
            }
            format = true;
        } else if (tokens[0] == "package" && tokens.size() == 2 && config.name.empty()
            && valid_package_name(tokens[1])) {
            config.name = tokens[1];
        } else if (tokens[0] == "version" && tokens.size() == 2 && config.version.empty()
            && valid_package_version(tokens[1])) {
            config.version = tokens[1];
        } else if (tokens[0] == "registry" && tokens.size() == 2 && !tokens[1].empty() && config.registry.empty()) {
            config.registry = tokens[1];
        } else if (tokens[0] == "dependency") {
            std::println("Error: {}:{}: replace 'dependency' with 'require' and declare configured target edges with --depends",
                path.string(), logical_line_number);
            return false;
        } else if (tokens[0] == "require") {
            if (!append_requirement(config.requirements, tokens, path, logical_line_number)) {
                return false;
            }
        } else {
            std::println("Error: {}:{}: invalid or duplicate '{}' directive", path.string(), logical_line_number,
                tokens[0]);
            return false;
        }
    }
    if (file.bad()) {
        std::println("Error: failed to read '{}'", path.string());
        return false;
    }
    if (!format || config.name.empty() || config.version.empty()) {
        std::println("Error: '{}' requires format 1, package and version", path.string());
        return false;
    }
    for (const auto& request : config.requirements) {
        if (request.name == config.name) {
            std::println("Error: bspm.manifest package '{}' cannot depend on itself", config.name);
            return false;
        }
    }
    return true;
}

auto read_text_file_if_present(const fs::path& path, bool& present, std::string& contents) -> bool {
    std::error_code ec;
    present = fs::exists(path, ec);
    if (ec) {
        std::println("Error: couldn't inspect '{}': {}", path.string(), ec.message());
        return false;
    }
    if (!present) {
        contents.clear();
        return true;
    }
    if (!fs::is_regular_file(path, ec)) {
        std::println("Error: '{}' is not a regular file", path.string());
        return false;
    }

    std::ifstream file { path, std::ios::binary };
    if (!file) {
        std::println("Error: failed to open '{}'", path.string());
        return false;
    }
    contents.assign(std::istreambuf_iterator<char> { file }, std::istreambuf_iterator<char> {});
    return true;
}

auto parse_lock_config(const fs::path& path, LockConfig& lock) -> bool {
    if (!read_text_file_if_present(path, lock.present, lock.original) || !lock.present) {
        std::println("Error: cannot read bspm.lock");
        return false;
    }
    std::istringstream input { lock.original };
    std::string line;
    std::size_t number = 0;
    while (std::getline(input, line)) {
        bool ok = true;
        auto tokens = tokenize_config_line(line, ++number, "bspm.lock", ok);
        if (!ok) {
            return false;
        }
        if (!tokens.empty()) {
            lock.entries.push_back(std::move(tokens));
        }
    }

    // Recognize complete layouts even on update. Never use a path from the lock for I/O.
    const auto& rows = lock.entries;
    std::size_t index = 0;
    const auto at = [&](std::string_view field, std::size_t size) {
        return index < rows.size() && rows[index].size() == size && rows[index][0] == field;
    };
    const auto invalid = [&](std::string_view field) {
        std::println("Error: invalid bspm.lock entry {} (expected {})", index + 1, field);
        return false;
    };
    if (!at("format", 2) || (rows[0][1] != "1" && rows[0][1] != "2")) {
        return invalid("format 1 or 2");
    }
    ++index;
    if (rows[0][1] == "1") {
        if (at("registry", 3) && !rows[1][1].empty() && valid_git_revision(rows[1][2])) {
            lock.layout = LockLayout::GitV1;
            lock.registry_source = rows[1][1];
            lock.registry_revision = rows[1][2];
        } else if (at("registry", 2)) {
            lock.layout = LockLayout::SnapshotV1;
        } else {
            return invalid("format 1 registry");
        }
    } else if (at("registry", 4) && rows[1][2] == "git" && valid_git_revision(rows[1][3])) {
        lock.registry_revision = rows[1][3];
    } else if (!at("registry", 3) || rows[1][2] != "local") {
        return invalid("format 2 registry");
    }
    ++index;
    const bool git_v1 = lock.layout == LockLayout::GitV1;
    const bool snapshot_v1 = lock.layout == LockLayout::SnapshotV1;
    if (!git_v1) {
        if (!snapshot_v1) {
            if (at("registry-source", 2) && !rows[index][1].empty()) {
                lock.registry_source = rows[index++][1];
            } else {
                lock.layout = LockLayout::SnapshotV2;
            }
        }
        const bool named = at("project", 3) && valid_package_name(rows[index][1]) && valid_package_version(rows[index][2]);
        const bool anonymous = !lock.registry_source.empty() && at("project", 2) && rows[index][1] == "anonymous";
        if (anonymous) {
            lock.layout = LockLayout::AnonymousV2;
        }
        if (!named && !anonymous) {
            return invalid("project");
        }
        ++index;
    }

    const auto requests = [&](bool direct) {
        std::unordered_set<std::string> seen;
        while (index < rows.size() && rows[index][0] != "package") {
            const auto& request = rows[index];
            VersionConstraint constraint;
            if ((request[0] != "dependency" && (snapshot_v1 || request[0] != "require"))
                || (direct && request[0] != (lock.registry_source.empty() ? "dependency" : "require"))
                || (request.size() != 2 && request.size() != 3) || !valid_package_name(request[1])
                || !seen.insert(request[1]).second
                || (request.size() == 3 && !parse_version_constraint(request[2], constraint))) {
                return invalid("unique dependency");
            }
            ++index;
        }
        return true;
    };
    if (!git_v1 && !requests(true)) {
        return false;
    }
    while (index < rows.size()) {
        const auto& row = rows[index];
        std::string version;
        std::size_t revision = 0;
        bool exact = false;
        if (!at("package", snapshot_v1 ? 3 : 4) || !valid_package_name(row[1]) || lock.packages.contains(row[1])
            || !exact_package_reference(row[2], version, revision, exact) || !exact
            || (!snapshot_v1 && !valid_git_revision(row[3]))) {
            return invalid("unique package with exact revision and source pin");
        }
        auto& pin = lock.packages[row[1]];
        pin.reference = row[2];
        ++index;
        if (!snapshot_v1) {
            pin.source_revision = row[3];
        }
        if (git_v1) {
            continue;
        }
        if (!at("source", 3) || rows[index][1] != "git" || rows[index][2].starts_with('-')) {
            return invalid("source git");
        }
        ++index;
        if (snapshot_v1) {
            if (!at("source-revision", 2) || !valid_git_revision(rows[index][1])) {
                return invalid("source-revision");
            }
            pin.source_revision = rows[index++][1];
        }
        if (at("build", 3) && rows[index][1] == "registry") {
            ++index;
            if (!at("recipe-fingerprint", 2) || rows[index][1].size() != 16
                || rows[index][1].find_first_not_of("0123456789abcdef") != std::string::npos) {
                return invalid("recipe-fingerprint");
            }
            ++index;
        } else if (!snapshot_v1 && at("build", 3) && rows[index][1] == "source") {
            ++index;
        } else {
            return invalid("build recipe");
        }
        if (!requests(false)) {
            return false;
        }
    }
    if (git_v1 && lock.packages.empty()) {
        return invalid("at least one package");
    }
    return true;
}

// Only a missing entry means "no input". An inaccessible path or a dangling link must not
// send a package project down the plain-folder build path or authorize a replacement.
auto package_file_type(const fs::path& path) -> fs::file_type {
    std::error_code ec;
    return fs::symlink_status(path, ec).type();
}

auto load_package_requirements(const fs::path& root, DependenciesConfig& dependencies, bool required) -> bool {
    if (package_file_type(root / RetiredDepsFileName) != fs::file_type::not_found) {
        std::println("Error: bspm.deps is retired. Move registry and require lines into bspm.manifest "
                     "with format 1, package and version, then remove bspm.deps in '{}'.", root.string());
        return false;
    }
    const auto path = root / ManifestFileName;
    const auto type = package_file_type(path);
    const auto legacy = root / LegacyDependenciesFileName;
    const auto legacy_type = package_file_type(legacy);
    std::error_code ec;
    if (legacy_type != fs::file_type::not_found
        && (type != fs::file_type::regular || legacy_type != fs::file_type::regular || fs::file_size(legacy, ec) != 0 || ec)) {
        std::println("Error: review legacy .dependencies in '{}' before using bspm.manifest.", root.string());
        return false;
    }
    if (!required && type == fs::file_type::not_found) {
        return true;
    }
    if (type != fs::file_type::regular) {
        std::println("Error: expected a regular file at '{}'", path.string());
        return false;
    }
    return parse_project_manifest(path, dependencies);
}

auto load_package_inputs(const fs::path& root, DependenciesConfig& dependencies, LockConfig& lock,
    PackageResolutionMode mode = PackageResolutionMode::UseLock) -> bool {
    if (!load_package_requirements(root, dependencies, mode == PackageResolutionMode::Inspect)) {
        return false;
    }
    const auto lock_path = root / LockFileName;
    const auto lock_type = package_file_type(lock_path);
    if (lock_type != fs::file_type::not_found) {
        if (lock_type != fs::file_type::regular) {
            std::println("Error: expected a regular file at '{}'", lock_path.string());
            return false;
        }
        // Full updates may replace stale pins, but must still recognize the existing layout.
        if (!parse_lock_config(lock_path, lock)) {
            return false;
        }
        if (dependencies.name.empty()) {
            std::println("Error: bspm.lock requires a matching bspm.manifest in '{}'", root.string());
            return false;
        }
        if (lock.requires_manifest_migration() && mode != PackageResolutionMode::Inspect) {
            std::println("Error: verify the old project identity and pins with 'bspm lock --migrate' before using bspm.lock");
            return false;
        }
    }
    const std::string_view registry = dependencies.registry.empty() ? DefaultRegistryUrl : dependencies.registry;
    if (lock.present && !lock.registry_source.empty() && lock.registry_source != registry
        && mode != PackageResolutionMode::UpdateAll) {
        std::println("Error: bspm.manifest selects registry '{}', but bspm.lock pins '{}'. Run 'bspm update' to switch.",
            registry, lock.registry_source);
        return false;
    }
    return true;
}

auto install_temporary_file(const fs::path& temporary_path, const fs::path& path,
    std::string_view description) -> bool {
    std::error_code install_ec;
#if defined(_WIN32) || defined(_WIN64)
    if (!MoveFileExW(temporary_path.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        install_ec = { static_cast<int>(GetLastError()), std::system_category() };
    }
#else
    fs::rename(temporary_path, path, install_ec);
#endif
    if (install_ec) {
        std::error_code cleanup_ec;
        fs::remove(temporary_path, cleanup_ec);
        std::println("Error: couldn't install {} '{}': {}", description, path.string(), install_ec.message());
        return false;
    }
    return true;
}

auto write_text_file_atomically(const fs::path& path, std::string_view contents,
    std::string_view description) -> bool {
    auto temporary_path = path;
    temporary_path += ".tmp";
    std::ofstream file { temporary_path, std::ios::binary | std::ios::trunc };
    if (!file) {
        std::println("Error: couldn't write {} '{}'", description, temporary_path.string());
        return false;
    }
    file << contents;
    file.close();
    if (!file) {
        std::println("Error: couldn't finish writing {} '{}'", description, temporary_path.string());
        return false;
    }
    return install_temporary_file(temporary_path, path, description);
}

auto lock_is_unchanged(const fs::path& path, const LockConfig& lock) -> bool {
    if (!lock.present) {
        return package_file_type(path) == fs::file_type::not_found;
    }
    bool present = false;
    std::string contents;
    return package_file_type(path) == fs::file_type::regular
        && read_text_file_if_present(path, present, contents) && present && contents == lock.original;
}

auto write_lock_config(const fs::path& path, const LockConfig& lock, const LockEntries& entries) -> bool {
    const auto staging = path.parent_path() / ".bspm.lock.tmp";
    std::error_code ec;
    if (!fs::create_directory(staging, ec)) {
        std::println("Error: cannot reserve '{}' for writing bspm.lock", staging.string());
        return false;
    }
    const auto temporary = staging / LockFileName;
    std::ofstream output { temporary, std::ios::binary };
    for (const auto& row : entries) {
        if (row.front() == "package" && entries.front()[1] == "2") {
            output << '\n';
        }
        output << row.front();
        for (std::size_t i = 1; i < row.size(); ++i) {
            const auto& value = row[i];
            output << ' ';
            if (value.starts_with('#') || value.find_first_of(" \t\"\\") != std::string::npos) {
                output << std::quoted(value);
            } else {
                output << value;
            }
        }
        output << '\n';
    }
    output.close();
    bool success = false;
    if (!output) {
        std::println("Error: failed to stage bspm.lock");
    } else if (!lock_is_unchanged(path, lock)) {
        std::println("Error: bspm.lock changed while resolving, retry the command");
    } else {
        success = install_temporary_file(temporary, path, "lockfile");
    }
    if (!success) {
        fs::remove(temporary, ec);
    }
    fs::remove(staging, ec);
    return success;
}

auto validate_registry_config(const fs::path& registry_root, std::string& registry_name) -> bool {
    const auto path = registry_root / "bspm.registry";
    std::ifstream file { path };
    if (!file) {
        std::println("Error: registry does not contain '{}'", path.string());
        return false;
    }

    registry_name.clear();
    std::string format;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(file, line)) {
        ++line_number;
        bool ok = true;
        const auto tokens = tokenize_config_line(line, line_number, "bspm.registry", ok);
        if (!ok) {
            return false;
        }
        if (tokens.empty()) {
            continue;
        }
        if (tokens[0] == "registry" && tokens.size() == 2 && registry_name.empty()) {
            registry_name = tokens[1];
        } else if (tokens[0] == "format" && tokens.size() == 2 && format.empty()) {
            format = tokens[1];
        } else {
            std::println("Error: invalid bspm.registry directive on line {}", line_number);
            return false;
        }
    }

    if (registry_name.empty() || format != "1") {
        std::println("Error: bspm.registry must declare a registry name and 'format 1'");
        return false;
    }
    return true;
}

auto parse_registry_baseline(const fs::path& registry_root, std::unordered_map<std::string, std::string>& baseline)
    -> bool {
    const auto path = registry_root / "bspm.baseline";
    std::ifstream file { path };
    if (!file) {
        std::println("Error: registry does not contain '{}'", path.string());
        return false;
    }

    std::string line;
    std::size_t line_number = 0;
    while (std::getline(file, line)) {
        ++line_number;
        bool ok = true;
        const auto tokens = tokenize_config_line(line, line_number, "bspm.baseline", ok);
        if (!ok) {
            return false;
        }
        if (tokens.empty()) {
            continue;
        }
        std::string version;
        std::size_t revision = 0;
        bool has_revision = false;
        if (tokens.size() != 3 || tokens[0] != "package" || !valid_package_name(tokens[1])
            || baseline.contains(tokens[1]) || !exact_package_reference(tokens[2], version, revision, has_revision)) {
            std::println("Error: bspm.baseline line {} expects a unique 'package <name> <version>'", line_number);
            return false;
        }
        baseline[tokens[1]] = tokens[2];
    }
    return true;
}

auto parse_package_metadata(const fs::path& path, PackageMetadata& metadata) -> bool {
    std::ifstream file { path };
    if (!file) {
        std::println("Error: package version does not contain '{}'", path.string());
        return false;
    }

    bool saw_package_revision = false;
    std::string line;
    std::size_t line_number = 0;
    std::size_t logical_line_number = 0;
    bool line_ok = true;
    while (read_continued_config_line(file, line, line_number, logical_line_number, "bspm.package", line_ok)) {
        if (!line_ok) {
            return false;
        }
        bool ok = true;
        const auto tokens = tokenize_config_line(line, logical_line_number, "bspm.package", ok);
        if (!ok) {
            return false;
        }
        if (tokens.empty()) {
            continue;
        }

        if (tokens[0] == "package" && tokens.size() == 2 && metadata.name.empty()) {
            metadata.name = tokens[1];
        } else if (tokens[0] == "version" && tokens.size() == 2 && metadata.version.empty()) {
            metadata.version = tokens[1];
        } else if (tokens[0] == "package-revision" && tokens.size() == 2 && !saw_package_revision) {
            if (!parse_nonnegative_number(tokens[1], metadata.package_revision)) {
                std::println("Error: invalid package revision '{}' in '{}'", tokens[1], path.string());
                return false;
            }
            saw_package_revision = true;
        } else if (tokens[0] == "source" && tokens.size() == 3 && metadata.source.empty()) {
            metadata.source_kind = tokens[1];
            metadata.source = tokens[2];
        } else if (tokens[0] == "source-revision" && tokens.size() == 2 && metadata.source_revision.empty()) {
            if (!valid_git_revision(tokens[1])) {
                std::println("Error: {}:{}: source-revision requires a 40-digit hexadecimal Git commit ID",
                    path.string(), logical_line_number);
                return false;
            }
            metadata.source_revision = tokens[1];
        } else if (tokens[0] == "build" && tokens.size() == 3 && metadata.build_location.empty()) {
            metadata.build_location = tokens[1];
            metadata.build_manifest = tokens[2];
        } else if (tokens[0] == "default-target" && tokens.size() == 2 && metadata.default_target.empty()) {
            metadata.default_target = tokens[1];
        } else if (tokens[0] == "export-target" && tokens.size() == 2
            && std::find(metadata.export_targets.begin(), metadata.export_targets.end(), tokens[1])
                == metadata.export_targets.end()) {
            metadata.export_targets.push_back(tokens[1]);
        } else if (tokens[0] == "require" || tokens[0] == "dependency") {
            if (!append_requirement(metadata.requirements, tokens, path, logical_line_number)) {
                return false;
            }
        } else {
            std::println("Error: invalid bspm.package directive on line {}", logical_line_number);
            return false;
        }
    }

    if (metadata.build_location == "registry" && metadata.build_manifest != "bspm.recipe") {
        std::println("Error: expected 'build registry bspm.recipe' for the package build recipe in '{}'", path.string());
        return false;
    }
    const auto recipe = metadata.build_manifest.lexically_normal();
    if (recipe.has_root_path() || (!recipe.empty() && *recipe.begin() == "..")) {
        std::println("Error: expected a package build recipe inside the package root in '{}'", path.string());
        return false;
    }
    if (!valid_package_name(metadata.name) || !valid_package_version(metadata.version) || !saw_package_revision
        || metadata.source_kind != "git" || metadata.source.empty() || metadata.source.front() == '-'
        || metadata.source_revision.empty()
        || (metadata.build_location != "registry" && metadata.build_location != "source")
        || metadata.build_manifest.empty()) {
        std::println("Error: incomplete or unsupported package metadata in '{}'", path.string());
        return false;
    }
    std::ranges::sort(metadata.requirements, {}, &PackageRequirement::name);
    return true;
}

auto run_git(std::span<const std::string> args) -> bool {
    Context context;
    return execute_command(context, "git", args);
}

auto read_first_line(const fs::path& path, std::string& line) -> bool {
    std::ifstream file { path };
    if (!file || !std::getline(file, line)) {
        return false;
    }
    while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) {
        line.pop_back();
    }
    return true;
}

auto git_directory_for(const fs::path& repository) -> fs::path {
    const auto dot_git = repository / ".git";
    std::error_code ec;
    if (fs::is_directory(dot_git, ec)) {
        return dot_git;
    }
    if (!fs::is_regular_file(dot_git, ec)) {
        return {};
    }

    std::string contents;
    if (!read_first_line(dot_git, contents) || !contents.starts_with("gitdir: ")) {
        return {};
    }
    fs::path git_directory { contents.substr(8) };
    if (git_directory.is_relative()) {
        git_directory = repository / git_directory;
    }
    return fs::absolute(git_directory).lexically_normal();
}

auto git_repository_revision(const fs::path& repository, std::string& revision) -> bool {
    const auto git_directory = git_directory_for(repository);
    if (git_directory.empty()) {
        return false;
    }

    std::string head;
    if (!read_first_line(git_directory / "HEAD", head)) {
        return false;
    }
    if (valid_git_revision(head)) {
        revision = head;
        return true;
    }

    constexpr std::string_view RefPrefix { "ref: " };
    if (!head.starts_with(RefPrefix)) {
        return false;
    }
    const fs::path ref_path { head.substr(RefPrefix.size()) };
    if (ref_path.is_absolute() || !head.substr(RefPrefix.size()).starts_with("refs/")) {
        return false;
    }
    const auto absolute_git_directory = fs::absolute(git_directory).lexically_normal();
    const auto absolute_ref_path = fs::absolute(git_directory / ref_path).lexically_normal();
    if (!path_is_within_or_equal(absolute_ref_path, absolute_git_directory)) {
        return false;
    }
    if (read_first_line(absolute_ref_path, revision) && valid_git_revision(revision)) {
        return true;
    }

    std::ifstream packed_refs { git_directory / "packed-refs" };
    std::string packed_line;
    const auto requested_ref = ref_path.generic_string();
    while (std::getline(packed_refs, packed_line)) {
        if (packed_line.empty() || packed_line.front() == '#' || packed_line.front() == '^') {
            continue;
        }
        const auto separator = packed_line.find(' ');
        if (separator == std::string::npos || packed_line.substr(separator + 1) != requested_ref) {
            continue;
        }
        revision = packed_line.substr(0, separator);
        return valid_git_revision(revision);
    }
    return false;
}

auto git_revisions_equal(std::string_view left, std::string_view right) -> bool {
    return left.size() == right.size() && std::equal(left.begin(), left.end(), right.begin(), [](char lhs, char rhs) {
        return std::tolower(static_cast<unsigned char>(lhs)) == std::tolower(static_cast<unsigned char>(rhs));
    });
}

auto checkout_registry_revision(const fs::path& registry_root, std::string_view revision) -> bool {
    std::string current_revision;
    if (git_repository_revision(registry_root, current_revision)
        && git_revisions_equal(current_revision, revision)) {
        return true;
    }

    const std::vector<std::string> fetch_args {
        "-C", path_arg(registry_root), "fetch", "--depth", "1", "origin", std::string { revision }
    };
    if (!run_git(fetch_args)) {
        return false;
    }
    const std::vector<std::string> checkout_args {
        "-C", path_arg(registry_root), "checkout", "--detach", std::string { revision }
    };
    return run_git(checkout_args);
}

auto materialize_registry(const ProjectConfig& project, std::string_view configured_registry,
    std::string_view locked_revision, fs::path& registry_root, std::string& registry_source,
    std::string& registry_revision, std::string& registry_name) -> bool {
    registry_source
        = configured_registry.empty() ? std::string { DefaultRegistryUrl } : std::string { configured_registry };
    fs::path local_candidate { registry_source };
    if (local_candidate.is_relative()) {
        local_candidate = project.root / local_candidate;
    }

    std::error_code ec;
    if (fs::is_directory(local_candidate, ec)) {
        registry_root = fs::absolute(local_candidate).lexically_normal();
        if (!git_repository_revision(registry_root, registry_revision)) {
            std::println("Error: registry '{}' must be a Git repository to create a reproducible lockfile",
                registry_root.string());
            return false;
        }
        if (!locked_revision.empty() && !git_revisions_equal(registry_revision, locked_revision)) {
            std::println("Error: local registry '{}' is at revision {}, but bspm.lock requires {}",
                registry_root.string(), registry_revision, locked_revision);
            return false;
        }
        return validate_registry_config(registry_root, registry_name);
    }

    registry_root = project.root / ".bspm" / "registry";
    if (!fs::is_directory(registry_root / ".git", ec)) {
        fs::create_directories(registry_root.parent_path(), ec);
        if (ec) {
            std::println("Error: couldn't create registry cache '{}': {}", registry_root.parent_path().string(),
                ec.message());
            return false;
        }
        if (fs::exists(registry_root, ec)) {
            std::println("Error: registry cache '{}' exists but is not a Git repository", registry_root.string());
            return false;
        }
        std::println("fetch registry: {}", registry_source);
        const std::vector<std::string> clone_args {
            "clone", "--depth", "1", quote_arg(registry_source), path_arg(registry_root)
        };
        if (!run_git(clone_args)) {
            fs::remove_all(registry_root, ec);
            return false;
        }
    } else {
        const std::vector<std::string> origin_args {
            "-C", path_arg(registry_root), "remote", "set-url", "origin", quote_arg(registry_source)
        };
        if (!run_git(origin_args)) {
            return false;
        }
        if (locked_revision.empty()) {
            std::println("update registry: {}", registry_source);
            const std::vector<std::string> fetch_args {
                "-C", path_arg(registry_root), "fetch", "--depth", "1", "origin"
            };
            if (!run_git(fetch_args)) {
                return false;
            }
            const std::vector<std::string> checkout_args {
                "-C", path_arg(registry_root), "checkout", "--detach", "FETCH_HEAD"
            };
            if (!run_git(checkout_args)) {
                return false;
            }
        }
    }

    if (!locked_revision.empty() && !checkout_registry_revision(registry_root, locked_revision)) {
        return false;
    }
    if (!git_repository_revision(registry_root, registry_revision)) {
        std::println("Error: couldn't determine registry revision for '{}'", registry_root.string());
        return false;
    }
    if (!locked_revision.empty() && !git_revisions_equal(registry_revision, locked_revision)) {
        std::println("Error: registry checkout is at revision {}, but bspm.lock requires {}", registry_revision,
            locked_revision);
        return false;
    }
    return validate_registry_config(registry_root, registry_name);
}

auto resolve_local_git_source(std::string_view source, const fs::path& package_metadata_path) -> std::string {
    fs::path candidate { source };
    if (candidate.is_relative() && source.find("://") == std::string_view::npos) {
        candidate = package_metadata_path.parent_path() / candidate;
        std::error_code ec;
        if (fs::exists(candidate, ec)) {
            return fs::absolute(candidate).lexically_normal().string();
        }
    }
    return std::string { source };
}

auto materialize_package_source(const ProjectConfig& project, const PackageMetadata& metadata,
    const fs::path& metadata_path, fs::path& source_root) -> bool {
    const auto package_cache
        = project.root / ".bspm" / "packages" / fs::path { metadata.name } / metadata.version;
    source_root = package_cache / "source";
    const auto revision_file = package_cache / "source-revision";

    std::ifstream revision_input { revision_file };
    std::string cached_revision;
    std::getline(revision_input, cached_revision);
    std::error_code ec;
    if (git_revisions_equal(cached_revision, metadata.source_revision)
        && fs::is_directory(source_root / ".git", ec)) {
        std::string checked_out_revision;
        if (git_repository_revision(source_root, checked_out_revision)
            && git_revisions_equal(checked_out_revision, metadata.source_revision)) {
            return true;
        }
    }

    fs::create_directories(package_cache, ec);
    if (ec) {
        std::println("Error: couldn't create package cache '{}': {}", package_cache.string(), ec.message());
        return false;
    }

    const auto source = resolve_local_git_source(metadata.source, metadata_path);
    if (!fs::is_directory(source_root / ".git", ec)) {
        if (fs::exists(source_root, ec)) {
            std::println("Error: package source cache '{}' exists but is not a Git repository", source_root.string());
            return false;
        }
        std::println("fetch package: {} {}", metadata.name, metadata.version);
        // A temporary clone must not share read-only Git objects with the source checkout.
        const std::vector<std::string> clone_args {
            "clone", "--no-checkout", "--no-hardlinks", quote_arg(source), path_arg(source_root)
        };
        if (!run_git(clone_args)) {
            fs::remove_all(source_root, ec);
            return false;
        }
    } else {
        const std::vector<std::string> origin_args {
            "-C", path_arg(source_root), "remote", "set-url", "origin", quote_arg(source)
        };
        if (!run_git(origin_args)) {
            return false;
        }
        const std::vector<std::string> fetch_args {
            "-C", path_arg(source_root), "fetch", "--depth", "1", "origin", metadata.source_revision
        };
        if (!run_git(fetch_args)) {
            return false;
        }
    }

    const std::vector<std::string> checkout_args {
        "-C", path_arg(source_root), "checkout", "--detach", metadata.source_revision
    };
    if (!run_git(checkout_args)) {
        return false;
    }

    std::ofstream revision_output { revision_file, std::ios::trunc };
    if (!revision_output) {
        std::println("Error: couldn't write package source revision '{}'", revision_file.string());
        return false;
    }
    revision_output << metadata.source_revision << '\n';
    return true;
}

auto check_package_recipe(const fs::path& root, const fs::path& recipe) -> bool {
    std::error_code ec;
    const auto package_root = fs::canonical(root, ec);
    if (!ec && !recipe.has_root_path()) {
        const auto path = fs::canonical(root / recipe, ec);
        if (!ec && path_is_within_or_equal(path, package_root) && fs::is_regular_file(path, ec)) {
            return true;
        }
    }
    std::println("Error: expected a package build recipe '{}' inside '{}'", recipe.string(), root.string());
    return false;
}

auto read_package_interface(const PackageMetadata& metadata, const fs::path& manifest_root,
    ProjectConfig& package_project, PackageTargetInterface& package_interface, const fs::path& source_root = {}) -> bool {
    if (!check_package_recipe(manifest_root, metadata.build_manifest)) {
        return false;
    }
    if (!parse_project_config(manifest_root / metadata.build_manifest, package_project, source_root)) {
        return false;
    }

    const auto local_target_exists = [&](std::string_view name) {
        return std::any_of(package_project.targets.begin(), package_project.targets.end(),
            [&](const auto& target) { return target.name == name; });
    };
    const auto& default_target
        = metadata.default_target.empty() ? package_project.default_target : metadata.default_target;
    if (!default_target.empty() && !local_target_exists(default_target)) {
        std::println("Error: package '{}' default target '{}' is not defined by its build recipe", metadata.name,
            default_target);
        return false;
    }
    for (const auto& exported_target : metadata.export_targets) {
        if (!local_target_exists(exported_target)) {
            std::println("Error: package '{}' export target '{}' is not defined by its build recipe", metadata.name,
                exported_target);
            return false;
        }
    }
    if (!default_target.empty() && !metadata.export_targets.empty()
        && std::find(metadata.export_targets.begin(), metadata.export_targets.end(), default_target)
            == metadata.export_targets.end()) {
        std::println("Error: package '{}' default target '{}' is not exported", metadata.name,
            default_target);
        return false;
    }

    if (!default_target.empty()) {
        package_interface.default_target = metadata.name + "::" + default_target;
    }
    for (const auto& target : package_project.targets) {
        package_interface.targets.insert(metadata.name + "::" + target.name);
    }
    if (metadata.export_targets.empty()) {
        package_interface.exported_targets = package_interface.targets;
    } else {
        for (const auto& exported_target : metadata.export_targets) {
            package_interface.exported_targets.insert(metadata.name + "::" + exported_target);
        }
    }

    return true;
}

auto import_package_targets(ProjectConfig& project, const PackageMetadata& metadata, const fs::path& source_root,
    const fs::path& metadata_path, PackageTargetInterface& package_interface) -> bool {
    const auto manifest_root = metadata.build_location == "registry" ? metadata_path.parent_path() : source_root;
    ProjectConfig package_project;
    if (!read_package_interface(metadata, manifest_root, package_project, package_interface, source_root)) {
        return false;
    }
    for (auto target : package_project.targets) {
        const auto local_name = target.name;
        target.name = metadata.name + "::" + local_name;
        target.package = true;
        target.path = fs::absolute(source_root / target.path).lexically_normal();
        if (!path_is_within_or_equal(target.path, source_root)) {
            std::println("Error: package target '{}' is outside its source tree", target.name);
            return false;
        }
        for (auto& dependency : target.dependencies) {
            if (!dependency.starts_with('@') && dependency.find("::") == std::string::npos) {
                dependency = metadata.name + "::" + dependency;
            }
        }

        // Legacy recipes declare their library edges in bspm.package, outside the target definition.
        if (target.name == package_interface.default_target) {
            for (const auto& request : metadata.requirements) {
                if (request.implicit_target) {
                    const auto alias = "@" + request.name;
                    if (std::find(target.dependencies.begin(), target.dependencies.end(), alias) == target.dependencies.end()) {
                        target.dependencies.push_back(alias);
                    }
                }
            }
        }
        if (find_target(project, target.name)) {
            std::println("Error: package target '{}' is defined more than once", target.name);
            return false;
        }
        project.targets.push_back(std::move(target));
    }
    return true;
}

auto resolve_and_validate_project_dependencies(
    ProjectConfig& project, const PackageTargetInterfaces& package_interfaces) -> bool {
    const auto package_owning_target = [&](std::string_view target_name) -> const std::string* {
        for (const auto& [package_name, package_interface] : package_interfaces) {
            if (package_interface.targets.contains(std::string { target_name })) {
                return &package_name;
            }
        }
        return nullptr;
    };

    for (auto& target : project.targets) {
        const auto* consumer_package = package_owning_target(target.name);
        for (auto& dependency : target.dependencies) {
            if (dependency.starts_with('@')) {
                const auto package_name = dependency.substr(1);
                const auto package = package_interfaces.find(package_name);
                if (!valid_package_name(package_name) || package == package_interfaces.end()) {
                    std::println("Error: target '{}' depends on unknown package alias '{}'", target.name, dependency);
                    return false;
                }
                if (package->second.default_target.empty()) {
                    std::println("Error: package '{}' does not declare a default target", package_name);
                    return false;
                }
                dependency = package->second.default_target;
            }

            if (!find_target(project, dependency)) {
                std::println("Error: target '{}' depends on unknown target '{}'", target.name, dependency);
                return false;
            }

            const auto* dependency_package = package_owning_target(dependency);
            if (consumer_package && !dependency_package) {
                std::println("Error: package target '{}' cannot depend on project target '{}'", target.name, dependency);
                return false;
            }
            if (dependency_package && (!consumer_package || *dependency_package != *consumer_package)) {
                const auto& package_interface = package_interfaces.at(*dependency_package);
                if (!package_interface.exported_targets.contains(dependency)) {
                    std::println("Error: target '{}' depends on unexported package target '{}'", target.name,
                        dependency);
                    return false;
                }
            }
        }
    }
    return true;
}

struct RegistryPackageCandidate {
    SemanticVersion semantic_version;
    PackageMetadata metadata;
    fs::path metadata_path;
};

struct PackageConstraintSource {
    VersionConstraint constraint;
    std::vector<std::string> path;
};

struct PendingPackageRequirement {
    PackageRequirement requirement;
    std::vector<std::string> path;
    bool allow_update { false };
};

struct PackageSolverState {
    std::unordered_map<std::string, std::vector<PackageConstraintSource>> constraints;
    std::unordered_map<std::string, std::size_t> selections;
    std::unordered_set<std::string> updateable_packages;
};

struct PackageResolutionFailure {
    std::size_t score { 0 };
    std::string message;
};

struct RegistryIndex {
    fs::path root;
    std::string name;
    std::unordered_map<std::string, std::string> baseline;
    std::unordered_map<std::string, std::vector<RegistryPackageCandidate>> candidates;
};

struct PackageSolution {
    std::vector<RegistryPackageCandidate> order;
    std::unordered_map<std::string, LockedPackage> packages;
};

auto package_reference(const RegistryPackageCandidate& candidate) -> std::string {
    return candidate.metadata.version + "#" + std::to_string(candidate.metadata.package_revision);
}

auto load_registry_package_candidates(const fs::path& registry_root, std::string_view package,
    std::vector<RegistryPackageCandidate>& candidates, std::string_view pinned_version = {}) -> bool {
    candidates.clear();
    const auto package_root = registry_root / "packages" / fs::path { package };
    std::error_code ec;
    const auto root_exists = fs::exists(package_root, ec);
    if (ec) {
        std::println("Error: couldn't inspect registry package '{}': {}", package_root.string(), ec.message());
        return false;
    }
    if (!root_exists) {
        return true;
    }
    if (!fs::is_directory(package_root, ec) || ec) {
        std::println("Error: registry package path '{}' is not a directory", package_root.string());
        return false;
    }

    for (fs::directory_iterator it { package_root, fs::directory_options::skip_permission_denied, ec }, end;
        !ec && it != end; it.increment(ec)) {
        std::error_code entry_ec;
        if (!it->is_directory(entry_ec)) {
            continue;
        }

        SemanticVersion semantic_version;
        const auto version = it->path().filename().string();
        if ((!pinned_version.empty() && version != pinned_version) || !parse_semantic_version(version, semantic_version)) {
            continue;
        }

        const auto metadata_path = it->path() / "bspm.package";
        if (package_file_type(metadata_path) == fs::file_type::not_found) {
            continue;
        }
        PackageMetadata metadata;
        if (!parse_package_metadata(metadata_path, metadata)) {
            return false;
        }
        if (metadata.name != package || metadata.version != version) {
            std::println("Error: package metadata '{}' does not match registry package '{} {}'", metadata_path.string(),
                package, version);
            return false;
        }
        candidates.push_back({
            .semantic_version = std::move(semantic_version),
            .metadata = std::move(metadata),
            .metadata_path = metadata_path,
        });
    }
    if (ec) {
        std::println("Error: couldn't inspect registry package '{}': {}", package_root.string(), ec.message());
        return false;
    }

    std::sort(candidates.begin(), candidates.end(), [](const auto& left, const auto& right) {
        const auto precedence = compare_semantic_versions(left.semantic_version, right.semantic_version);
        if (precedence != 0) {
            return precedence > 0;
        }
        if (left.metadata.package_revision != right.metadata.package_revision) {
            return left.metadata.package_revision > right.metadata.package_revision;
        }
        return left.metadata.version > right.metadata.version;
    });
    return true;
}

auto package_constraint_text(const PackageRequirement& requirement,
    const std::unordered_map<std::string, std::string>& baseline, std::string& text) -> bool {
    text = requirement.version;
    if (!text.empty()) {
        return true;
    }
    const auto baseline_it = baseline.find(requirement.name);
    if (baseline_it == baseline.end()) {
        return false;
    }
    text = baseline_it->second;
    return true;
}

auto candidate_satisfies_constraints(
    const RegistryPackageCandidate& candidate, std::span<const PackageConstraintSource> constraints) -> bool {
    return std::all_of(constraints.begin(), constraints.end(), [&](const auto& source) {
        return version_constraint_matches(
            source.constraint, candidate.semantic_version, candidate.metadata.package_revision);
    });
}

auto package_constraint_path(const PackageConstraintSource& source, std::string_view package) -> std::string {
    std::string result;
    for (const auto& segment : source.path) {
        if (!result.empty()) {
            result += " -> ";
        }
        result += segment;
    }
    if (result.empty()) {
        result = "project";
    }
    result += " requires ";
    result += package;
    result += " ";
    result += source.constraint.text;
    return result;
}

auto record_package_resolution_failure(PackageResolutionFailure& failure, std::string_view package,
    std::span<const PackageConstraintSource> constraints, std::string_view reason = {}) -> void {
    std::size_t score = constraints.size() * 100;
    std::string message = "cannot resolve package '" + std::string { package } + "'";
    if (!reason.empty()) {
        message += ": ";
        message += reason;
    }
    for (const auto& constraint : constraints) {
        score += constraint.path.size();
        message += "\n  ";
        message += package_constraint_path(constraint, package);
    }
    if (score >= failure.score) {
        failure.score = score;
        failure.message = std::move(message);
    }
}

auto normalize_registry_root(const fs::path& argument, fs::path& root) -> bool {
    root = fs::absolute(argument).lexically_normal();
    std::error_code ec;
    if (fs::is_regular_file(root, ec) && root.filename() == "bspm.registry") {
        root = root.parent_path();
    }
    ec.clear();
    if (!fs::is_directory(root, ec)) {
        std::println("Error: '{}' is not a registry directory", root.string());
        return false;
    }
    return true;
}

auto load_registry_index(const fs::path& root, RegistryIndex& registry) -> bool {
    if (!normalize_registry_root(root, registry.root) || !validate_registry_config(registry.root, registry.name)
        || !parse_registry_baseline(registry.root, registry.baseline)) {
        return false;
    }
    return true;
}

auto registry_candidates_for(RegistryIndex& registry, std::string_view package, std::string_view pinned_version = {})
    -> std::vector<RegistryPackageCandidate>* {
    auto cached = registry.candidates.find(std::string { package });
    if (cached != registry.candidates.end()) {
        return &cached->second;
    }

    std::vector<RegistryPackageCandidate> candidates;
    if (!load_registry_package_candidates(registry.root, package, candidates, pinned_version)) {
        return nullptr;
    }
    return &registry.candidates.emplace(std::string { package }, std::move(candidates)).first->second;
}

// Read registry metadata only. Source checkouts, target imports and lock writes belong to callers.
auto resolve_package_graph(RegistryIndex& registry, const DependenciesConfig& dependencies,
    const LockConfig& lock, PackageResolutionMode mode, std::string_view update_package, PackageSolution& solution)
    -> bool {
    if (mode == PackageResolutionMode::UpdatePackage
        && std::none_of(dependencies.requirements.begin(), dependencies.requirements.end(),
            [&](const auto& requirement) { return requirement.name == update_package; })) {
        std::println("Error: '{}' is not a direct requirement in bspm.manifest", update_package);
        return false;
    }

    const auto root_name = dependencies.name.empty() ? std::string { "project" } : dependencies.name;
    PackageResolutionFailure resolution_failure;
    PackageSolverState solved_state;
    bool resolver_error = false;
    const auto pinned = [&](const PackageSolverState& state, const std::string& name) {
        return lock.present && mode != PackageResolutionMode::UpdateAll
            && !(mode == PackageResolutionMode::UpdatePackage && state.updateable_packages.contains(name));
    };

    std::function<bool(PackageSolverState, std::vector<PendingPackageRequirement>)> solve_packages
        = [&](PackageSolverState state, std::vector<PendingPackageRequirement> pending) {
              if (pending.empty()) {
                  solved_state = std::move(state);
                  return true;
              }

              auto current = std::move(pending.back());
              pending.pop_back();
              const auto& name = current.requirement.name;
              // A cyclic candidate can still be replaced by an older compatible release.
              if (name == dependencies.name
                  || std::find(current.path.begin() + 1, current.path.end(), name) != current.path.end()) {
                  std::string path;
                  for (const auto& parent : current.path) {
                      path += parent + " -> ";
                  }
                  if (resolution_failure.score < current.path.size() * 100) {
                      resolution_failure.score = current.path.size() * 100;
                      resolution_failure.message = "cyclic package dependency involving '" + name + "': " + path + name;
                  }
                  return false;
              }
              if (current.allow_update) {
                  state.updateable_packages.insert(name);
              }
              const bool use_locked_package = pinned(state, name);
              std::string constraint_text;
              if (use_locked_package && current.requirement.version.empty() && lock.packages.contains(name)) {
                  constraint_text = lock.packages.at(name).reference;
              } else if (!package_constraint_text(current.requirement, registry.baseline, constraint_text)) {
                  PackageConstraintSource source { .constraint = {}, .path = current.path };
                  source.constraint.text = "<missing baseline>";
                  state.constraints[name].push_back(std::move(source));
                  record_package_resolution_failure(resolution_failure, name,
                      state.constraints[name], "no requested version or registry baseline");
                  return false;
              }

              VersionConstraint constraint;
              if (!parse_version_constraint(constraint_text, constraint)) {
                  PackageConstraintSource source { .constraint = {}, .path = current.path };
                  source.constraint.text = constraint_text;
                  state.constraints[name].push_back(std::move(source));
                  record_package_resolution_failure(resolution_failure, name,
                      state.constraints[name], "invalid semantic-version constraint");
                  return false;
              }
              state.constraints[name].push_back({
                  .constraint = std::move(constraint),
                  .path = current.path,
              });

              // A full lock check must not depend on unrelated releases in a local snapshot.
              std::string_view pinned_version;
              if (use_locked_package && mode != PackageResolutionMode::UpdatePackage && lock.packages.contains(name)) {
                  const std::string_view reference = lock.packages.at(name).reference;
                  pinned_version = reference.substr(0, reference.find('#'));
              }
              auto* candidates = registry_candidates_for(registry, name, pinned_version);
              if (!candidates) {
                  resolver_error = true;
                  return false;
              }
              if (candidates->empty()) {
                  record_package_resolution_failure(resolution_failure, name, state.constraints.at(name),
                      pinned_version.empty() ? "package is not present in the registry"
                                             : "missing bspm.package for the locked version");
                  return false;
              }
              const auto& constraints = state.constraints.at(name);
              if (const auto selected = state.selections.find(name);
                  selected != state.selections.end()) {
                  if (candidate_satisfies_constraints((*candidates)[selected->second], constraints)) {
                      return solve_packages(std::move(state), std::move(pending));
                  }
                  record_package_resolution_failure(resolution_failure, name, constraints,
                      "selected versions have incompatible requirements");
                  return false;
              }

              std::vector<std::size_t> candidate_indices;
              if (use_locked_package) {
                  const auto locked = lock.packages.find(name);
                  if (locked == lock.packages.end()) {
                      record_package_resolution_failure(resolution_failure, name, constraints,
                          "bspm.lock is out of date because the package is not locked; run 'bspm update'");
                      return false;
                  }
                  for (std::size_t index = 0; index < candidates->size(); ++index) {
                      if (package_reference((*candidates)[index]) == locked->second.reference) {
                          candidate_indices.push_back(index);
                          break;
                      }
                  }
                  if (candidate_indices.empty()) {
                      record_package_resolution_failure(resolution_failure, name, constraints,
                          "locked version '" + locked->second.reference + "' is unavailable in the pinned registry");
                      return false;
                  }
              } else {
                  candidate_indices.resize(candidates->size());
                  for (std::size_t index = 0; index < candidates->size(); ++index) {
                      candidate_indices[index] = index;
                  }
              }

              for (const auto candidate_index : candidate_indices) {
                  const auto& candidate = (*candidates)[candidate_index];
                  if (!candidate_satisfies_constraints(candidate, constraints)) {
                      continue;
                  }

                  auto branch = state;
                  branch.selections[name] = candidate_index;
                  auto branch_pending = pending;
                  auto dependency_path = current.path;
                  dependency_path.push_back(name);
                  const bool update_dependencies = branch.updateable_packages.contains(name);
                  for (auto dependency = candidate.metadata.requirements.rbegin();
                      dependency != candidate.metadata.requirements.rend(); ++dependency) {
                      branch_pending.push_back({
                          .requirement = *dependency,
                          .path = dependency_path,
                          .allow_update = update_dependencies,
                      });
                  }
                  if (solve_packages(std::move(branch), std::move(branch_pending))) {
                      return true;
                  }
                  if (resolver_error) {
                      return false;
                  }
              }

              record_package_resolution_failure(resolution_failure, name, constraints,
                  use_locked_package
                      ? "bspm.lock is out of date because its locked version does not satisfy all constraints; run 'bspm update'"
                      : "no available version satisfies all constraints");
              return false;
          };

    // Stabilize solver choices and output without reordering the project's own target dependencies.
    auto roots = dependencies.requirements;
    std::ranges::sort(roots, {}, &PackageRequirement::name);
    std::vector<PendingPackageRequirement> pending;
    for (auto requirement = roots.rbegin(); requirement != roots.rend(); ++requirement) {
        if (mode != PackageResolutionMode::UpdatePackage || requirement->name != update_package) {
            pending.push_back({ .requirement = *requirement, .path = { root_name } });
        }
    }
    if (mode == PackageResolutionMode::UpdatePackage) {
        const auto root = std::find_if(dependencies.requirements.begin(), dependencies.requirements.end(),
            [&](const auto& requirement) { return requirement.name == update_package; });
        pending.push_back({ .requirement = *root, .path = { root_name }, .allow_update = true });
    }

    if (!solve_packages({}, std::move(pending))) {
        if (!resolver_error) {
            std::println("Error: {}", resolution_failure.message);
        }
        return false;
    }

    // Check every pin before fetching any source and emit each library once, dependencies first.
    std::function<bool(const std::string&)> append = [&](const std::string& name) {
        if (solution.packages.contains(name)) {
            return true;
        }
        const auto& candidate = registry.candidates.at(name).at(solved_state.selections.at(name));
        if (candidate.metadata.build_location == "registry"
            && !check_package_recipe(candidate.metadata_path.parent_path(), candidate.metadata.build_manifest)) {
            return false;
        }
        const auto reference = package_reference(candidate);
        if (pinned(solved_state, name)) {
            const auto& locked = lock.packages.at(name);
            if (locked.reference != reference || !git_revisions_equal(locked.source_revision, candidate.metadata.source_revision)) {
                std::println("Error: locked package '{} {}' does not match the pinned registry metadata", name, reference);
                return false;
            }
        }
        for (const auto& request : candidate.metadata.requirements) {
            if (!append(request.name)) {
                return false;
            }
        }
        solution.packages.emplace(name, LockedPackage { reference, candidate.metadata.source_revision });
        solution.order.push_back(candidate);
        return true;
    };
    for (const auto& request : roots) {
        if (!append(request.name)) {
            return false;
        }
    }
    if ((mode == PackageResolutionMode::UseLock || mode == PackageResolutionMode::Inspect) && lock.present
        && solution.packages.size() != lock.packages.size()) {
        std::println("Error: bspm.lock contains packages that are no longer required; run 'bspm update'");
        return false;
    }
    return true;
}

// Git format 1 locks identify recipes only by the Git tree. Do not migrate uncommitted edits
// into a supposedly reproducible lock. Use local objects only and leave the index untouched.
auto check_registry_tree(const RegistryIndex& registry, const std::string& revision, const PackageSolution& solution)
    -> bool {
    if (revision.empty()) {
        return true;
    }
    std::vector<fs::path> files { "bspm.registry", "bspm.baseline" };
    for (const auto& candidate : solution.order) {
        const auto relative = candidate.metadata_path.lexically_relative(registry.root);
        files.push_back(relative);
        if (candidate.metadata.build_location == "registry") {
            files.push_back((relative.parent_path() / candidate.metadata.build_manifest).lexically_normal());
        }
    }
    std::vector<std::string> args { "--no-optional-locks", "--literal-pathspecs", "-c", "protocol.allow=never",
        "-C", path_arg(registry.root), "diff", "--quiet", "--no-ext-diff", "--no-textconv", revision, "--" };
    for (const auto& file : files) {
        // diff alone ignores newly created, untracked files.
        const std::array<std::string, 7> exists { "-c", "protocol.allow=never", "-C", path_arg(registry.root),
            "cat-file", "-e", quote_arg(revision + ":" + file.generic_string()) };
        if (!run_git(exists)) {
            std::println("Error: '{}' is missing from registry revision {}", file.generic_string(), revision);
            return false;
        }
        args.push_back(path_arg(file));
    }
    if (!run_git(args)) {
        std::println("Error: registry files do not match the pinned registry revision {}", revision);
        return false;
    }
    return true;
}

struct PackageFingerprint : Fingerprint {
    auto file(const fs::path& path) -> bool {
        if (package_file_type(path) != fs::file_type::regular) {
            return false;
        }
        std::ifstream input { path, std::ios::binary };
        std::array<char, 16384> buffer;
        while (input) {
            input.read(buffer.data(), buffer.size());
            add({ buffer.data(), static_cast<std::size_t>(input.gcount()) });
        }
        return input.eof() && !input.bad();
    }
};

auto recipe_fingerprint(const fs::path& path, std::string& result) -> bool {
    // Use line-delimited FNV-1a, independent of checkout line endings.
    std::ifstream stream { path, std::ios::binary };
    PackageFingerprint fingerprint;
    std::string line;
    while (std::getline(stream, line)) {
        if (line.ends_with('\r')) {
            line.pop_back();
        }
        fingerprint.add(line);
    }
    if (stream.bad() || !stream.eof()) {
        std::println("Error: cannot read package recipe '{}'", path.string());
        return false;
    }
    result = fingerprint.key();
    return true;
}

auto append_lock_requests(LockEntries& entries, const std::vector<PackageRequirement>& requests) -> void {
    for (const auto& request : requests) {
        entries.push_back({ request.implicit_target ? "dependency" : "require", request.name });
        if (!request.version.empty()) {
            std::string normalized;
            bool separator = false;
            for (char c : request.version) {
                if (c == ',' || std::isspace(static_cast<unsigned char>(c))) {
                    separator = true;
                } else {
                    if (separator && !normalized.empty()) {
                        normalized += ',';
                    }
                    normalized += c;
                    separator = false;
                }
            }
            entries.back().push_back(std::move(normalized));
        }
    }
}

auto make_lock_entries(const DependenciesConfig& dependencies, const RegistryIndex& registry,
    const std::string& revision, const PackageSolution& solution, LockLayout layout, LockEntries& entries) -> bool {
    const auto source = dependencies.registry.empty() ? std::string { DefaultRegistryUrl } : dependencies.registry;
    if (layout == LockLayout::GitV1) {
        entries = { { "format", "1" }, { "registry", source, revision } };
        for (const auto& [name, pin] : solution.packages) {
            entries.push_back({ "package", name, pin.reference, pin.source_revision });
        }
        std::sort(entries.begin() + 2, entries.end());
        return true;
    }
    const bool snapshot_v1 = layout == LockLayout::SnapshotV1;
    if (snapshot_v1) {
        entries = { { "format", "1" }, { "registry", registry.name } };
    } else {
        entries = { { "format", "2" } };
        if (revision.empty()) {
            entries.push_back({ "registry", registry.name, "local" });
        } else {
            entries.push_back({ "registry", registry.name, "git", revision });
        }
        if (layout != LockLayout::SnapshotV2) {
            entries.push_back({ "registry-source", source });
        }
    }
    if (layout == LockLayout::AnonymousV2) {
        entries.push_back({ "project", "anonymous" });
    } else {
        entries.push_back({ "project", dependencies.name, dependencies.version });
    }
    auto roots = dependencies.requirements;
    std::ranges::sort(roots, {}, &PackageRequirement::name);
    // Only the old snapshot locks spelled direct requests "dependency".
    if (snapshot_v1 || layout == LockLayout::SnapshotV2) {
        for (auto& root : roots) {
            root.implicit_target = true;
        }
    }
    append_lock_requests(entries, roots);
    for (const auto& candidate : solution.order) {
        const auto& package = candidate.metadata;
        entries.push_back({ "package", package.name, package_reference(candidate) });
        if (!snapshot_v1) {
            entries.back().push_back(package.source_revision);
        }
        entries.push_back({ "source", "git", package.source });
        if (snapshot_v1) {
            entries.push_back({ "source-revision", package.source_revision });
        }
        if (package.build_location == "registry") {
            const auto path = candidate.metadata_path.parent_path() / package.build_manifest;
            std::string fingerprint;
            if (!recipe_fingerprint(path, fingerprint)) {
                return false;
            }
            entries.push_back({ "build", "registry", path.lexically_relative(registry.root).generic_string() });
            entries.push_back({ "recipe-fingerprint", fingerprint });
        } else {
            // The pinned source commit covers this recipe. Verification must not fetch the source.
            entries.push_back({ "build", "source", package.build_manifest.generic_string() });
        }
        append_lock_requests(entries, package.requirements);
    }
    return true;
}

auto verify_lock_entries(const DependenciesConfig& dependencies, const RegistryIndex& registry,
    const std::string& revision, const PackageSolution& solution, const LockConfig& lock) -> bool {
    // Git format 1 only records the registry and package pins checked by the resolver.
    if (!lock.present || lock.layout == LockLayout::GitV1) {
        return true;
    }
    LockEntries expected;
    if (!make_lock_entries(dependencies, registry, revision, solution, lock.layout, expected)) {
        return false;
    }
    const auto mismatch = std::ranges::mismatch(expected, lock.entries);
    if (mismatch.in1 != expected.end() || mismatch.in2 != lock.entries.end()) {
        std::println("Error: bspm.lock is out of date at entry {} (expected {})",
            mismatch.in1 - expected.begin() + 1, mismatch.in1 == expected.end() ? "end of file" : mismatch.in1->front());
        return false;
    }
    return true;
}

auto resolution_command(std::string_view command, std::span<const std::string_view> args) -> bool {
    fs::path root, registry_path;
    const bool locking = command == LockTag;
    std::string_view option;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const auto arg = args[i];
        if ((arg == "--registry" || arg == ChangeDirectoryOptTag) && i + 1 < args.size()
            && !args[i + 1].empty() && !is_option_argument(args[i + 1])) {
            auto& path = arg == "--registry" ? registry_path : root;
            if (!path.empty()) {
                std::println("Error: duplicate {} argument '{}'", command, arg);
                return false;
            }
            path = args[++i];
        } else if (option.empty() && (locking ? arg == "--check" || arg == "--migrate" || arg == "--update"
                                             : arg == LockedOptTag)) {
            option = arg;
        } else if (!arg.empty() && !is_option_argument(arg) && root.empty()) {
            root = arg;
        } else {
            std::println("Error: invalid {} argument '{}'. See 'bspm help {}'.", command, arg, command);
            return false;
        }
    }
    if (root.empty()) {
        root = ".";
    }
    const bool refresh = option == "--update";
    const bool migrate = option == "--migrate";
    DependenciesConfig dependencies;
    LockConfig lock;
    if (!load_package_inputs(root, dependencies, lock, PackageResolutionMode::Inspect)) {
        return false;
    }
    if (!lock.present && (option == LockedOptTag || option == "--check" || migrate)) {
        std::println("Error: missing bspm.lock in '{}'", root.string());
        return false;
    }
    if (refresh && lock.layout != LockLayout::Current) {
        std::println("Error: verify and migrate the legacy bspm.lock with 'bspm lock --migrate' first");
        return false;
    }
    const bool writing = locking && (!lock.present || refresh || (migrate && lock.layout != LockLayout::Current));
    if (registry_path.empty()) {
        std::error_code ec;
        const fs::path configured = root / dependencies.registry;
        if (dependencies.registry.empty() || !fs::is_directory(configured, ec)) {
            std::println("Error: {} requires a local registry. Supply --registry <path>.", command);
            return false;
        }
        registry_path = configured;
    }
    RegistryIndex registry;
    if (!load_registry_index(registry_path, registry)) {
        return false;
    }
    std::string revision;
    if (lock.present && !refresh && !lock.registry_revision.empty()) {
        if (!git_repository_revision(registry.root, revision) || !git_revisions_equal(revision, lock.registry_revision)) {
            std::println("Error: bspm.lock requires registry revision {}", lock.registry_revision);
            return false;
        }
        revision = lock.registry_revision;
    } else if (writing && package_file_type(registry.root / ".git") != fs::file_type::not_found
        && !git_repository_revision(registry.root, revision)) {
        std::println("Error: cannot identify the Git revision of registry '{}'", registry.root.string());
        return false;
    }
    PackageSolution solution;
    const auto mode = refresh ? PackageResolutionMode::UpdateAll : PackageResolutionMode::Inspect;
    if (!resolve_package_graph(registry, dependencies, lock, mode, {}, solution)
        || (!refresh && !verify_lock_entries(dependencies, registry, revision, solution, lock))
        || !check_registry_tree(registry, revision, solution)) {
        return false;
    }
    if (writing) {
        LockEntries entries;
        if (!make_lock_entries(dependencies, registry, revision, solution, LockLayout::Current, entries)
            || !write_lock_config(root / LockFileName, lock, entries)) {
            return false;
        }
    }
    if (locking) {
        std::println("{} '{}' ({} packages)", writing ? (migrate ? "Migrated" : "Wrote") : "Verified",
            (root / LockFileName).string(), solution.order.size());
        return true;
    }
    if (!dependencies.name.empty()) {
        std::println("project {} {}", dependencies.name, dependencies.version);
    }
    for (const auto& candidate : solution.order) {
        const auto& metadata = candidate.metadata;
        std::println("package {} {}", metadata.name, package_reference(candidate));
        std::println("  source-revision {}", metadata.source_revision);
        for (const auto& edge : metadata.requirements) {
            std::println("  dependency {} {}", edge.name, solution.packages.at(edge.name).reference);
        }
    }
    return true;
}

// The graph key selects a cache. Recheck its inputs and the complete solution before use.
auto package_cache_path(const ProjectConfig& project, const LockEntries& entries, LockLayout layout) -> fs::path {
    PackageFingerprint fingerprint;
    // Older Git snapshots could contain recipes never verified against the Git pin.
    if (layout == LockLayout::GitV1) {
        fingerprint.add("verified-native-v1");
    }
    for (const auto& row : entries) {
        for (const auto& field : row) {
            fingerprint.add(field);
        }
        fingerprint.add("\n");
    }
    return project.root / ".bspm" / "v1" / fingerprint.key();
}

auto package_profile(const Context& context) -> std::string {
    PackageFingerprint compiler;
    auto add_driver = [&](const std::string& driver) {
        auto executable = find_executable_on_path(driver);
        if (executable.empty()) {
            executable = context.msvc_dev_cmd;
        }
        std::error_code ec;
        compiler.add(executable.generic_string());
        compiler.add(std::to_string(fs::last_write_time(executable, ec).time_since_epoch().count()));
        compiler.add(std::to_string(fs::file_size(executable, ec)));
    };
    add_driver(context.cpp_c);
    if (context.cc != context.cpp_c) {
        add_driver(context.cc);
    }
    compiler.add(std::to_string(sizeof(void*)));
#if defined(__aarch64__) || defined(_M_ARM64)
    compiler.add("arm64");
#elif defined(__x86_64__) || defined(_M_X64)
    compiler.add("x64");
#elif defined(__arm__) || defined(_M_ARM)
    compiler.add("arm");
#elif defined(__i386__) || defined(_M_IX86)
    compiler.add("x86");
#endif
    for (const auto* name : { "VSCMD_ARG_TGT_ARCH", "VCToolsVersion", "PROCESSOR_ARCHITECTURE" }) {
        if (const auto* value = std::getenv(name)) {
            compiler.add(value);
        }
    }
    return std::format("{}-{}-{}", compiler_build_name(context), build_mode_name(context), compiler.key());
}

auto snapshot_fingerprint(const fs::path& inputs, std::string& result) -> bool {
    std::error_code ec;
    std::vector<fs::path> files;
    for (fs::recursive_directory_iterator it { inputs, ec }, end; !ec && it != end; it.increment(ec)) {
        if (it->is_symlink(ec)) {
            std::println("Error: unsupported symbolic link in package inputs '{}'", it->path().string());
            return false;
        }
        if (!it->is_directory(ec)) {
            files.push_back(it->path());
        }
    }
    if (ec || files.empty()) {
        return false;
    }
    std::sort(files.begin(), files.end());
    PackageFingerprint fingerprint;
    for (const auto& file : files) {
        fingerprint.add(file.lexically_relative(inputs).generic_string());
        if (!fingerprint.file(file)) {
            return false;
        }
    }
    result = fingerprint.key();
    return true;
}

auto verify_package_snapshot(const fs::path& cache) -> bool {
    std::string expected, actual;
    if (!read_first_line(cache / "inputs.id", expected)
        || !snapshot_fingerprint(cache / "inputs", actual) || expected != actual) {
        std::println("Error: incomplete or modified package cache '{}'. Remove it and reinstall.", cache.string());
        return false;
    }
    return true;
}

auto export_package_commit(const fs::path& repo, const PackageMetadata& metadata, const fs::path& destination) -> bool {
    std::error_code ec;
    fs::create_directories(destination, ec);
    // Restore from the object database, never from a possibly dirty working tree or index.
    const std::vector<std::string> args { "--no-optional-locks", "-c", "protocol.allow=never",
        "-c", "core.autocrlf=false", "-c", "core.longpaths=true", "-C", path_arg(repo),
        quote_arg("--work-tree=" + destination.generic_string()), "restore", "--source=" + metadata.source_revision,
        "--worktree", "--", "." };
    if (ec || !run_git(args)) {
        std::println("Error: cannot export '{}' at {} from '{}'", metadata.name, metadata.source_revision, repo.string());
        return false;
    }
    return true;
}

auto export_pinned_package(const ProjectConfig& project, const RegistryPackageCandidate& candidate,
    const PackageOptions& options, const fs::path& destination) -> bool {
    const auto& metadata = candidate.metadata;
    fs::path repo;
    std::error_code ec;
    if (!options.mirrors.empty()) {
        repo = options.mirrors / metadata.name;
    } else {
        const auto declared = resolve_local_git_source(metadata.source, candidate.metadata_path);
        if (fs::is_directory(fs::path { declared } / ".git", ec)) {
            repo = declared;
        } else {
            repo = project.root / ".bspm" / "packages" / metadata.name / metadata.version / "source";
            if (!options.offline && !materialize_package_source(project, metadata, candidate.metadata_path, repo)) {
                return false;
            }
        }
    }
    if (!fs::exists(repo / ".git", ec)) {
        std::println("Error: {}source unavailable for '{}'. Supply --source-dir with a Git checkout per package.",
            options.offline ? "offline " : "", metadata.name);
        return false;
    }
    return export_package_commit(repo, metadata, destination);
}

auto package_source_directory(const fs::path& inputs, std::string name) -> fs::path {
    // A scoped package must never be exported inside a different package's source tree.
    std::replace(name.begin(), name.end(), '/', '@');
    return inputs / "src" / name;
}

auto stage_package_inputs(const ProjectConfig& project, const RegistryIndex& registry, const PackageSolution& solution,
    const PackageOptions& options, const fs::path& stage) -> bool {
    const auto inputs = stage / "inputs";
    const auto copy = [&](const fs::path& file) {
        const auto relative = file.lexically_normal().lexically_relative(registry.root);
        if (relative.empty() || *relative.begin() == ".." || package_file_type(file) != fs::file_type::regular) {
            return false;
        }
        const auto destination = inputs / "registry" / relative;
        std::error_code ec;
        fs::create_directories(destination.parent_path(), ec);
        return !ec && fs::copy_file(file, destination, ec);
    };
    if (!copy(registry.root / "bspm.registry") || !copy(registry.root / "bspm.baseline")) {
        return false;
    }
    for (const auto& candidate : solution.order) {
        const auto& metadata = candidate.metadata;
        if (!copy(candidate.metadata_path)
            || (metadata.build_location == "registry" && !copy(candidate.metadata_path.parent_path() / metadata.build_manifest))
            || !export_pinned_package(project, candidate, options, package_source_directory(inputs, metadata.name))) {
            return false;
        }
    }
    std::string digest;
    return snapshot_fingerprint(inputs, digest)
        && write_text_file_atomically(stage / "inputs.id", digest + "\n", "package fingerprint");
}

auto restore_package_inputs(const ProjectConfig& project, const RegistryIndex& registry,
    const PackageSolution& solution, const PackageOptions& options) -> bool {
    const auto& cache = project.package_cache;
    std::error_code ec;
    if (package_file_type(cache) != fs::file_type::not_found) {
        return verify_package_snapshot(cache);
    }
    const auto root = fs::weakly_canonical(project.root, ec);
    if (ec || fs::weakly_canonical(cache.parent_path(), ec) != root / ".bspm" / "v1" || ec) {
        std::println("Error: package cache must stay inside '{}'", project.root.string());
        return false;
    }
    auto stage = cache;
    stage += ".tmp";
    if (!fs::create_directories(stage, ec)) {
        std::println("Error: cannot reserve package staging directory '{}'", stage.string());
        return false;
    }
    if (stage_package_inputs(project, registry, solution, options, stage)) {
        fs::rename(stage, cache, ec);
        if (!ec) {
            return true;
        }
    }
    std::println("Error: failed to restore package inputs for '{}'", project.root.string());
    fs::remove_all(stage, ec);
    return false;
}

auto import_package_solution(ProjectConfig& project, const PackageSolution& solution) -> bool {
    PackageTargetInterfaces interfaces;
    for (const auto& candidate : solution.order) {
        fs::path source_root;
        auto& interface_info = interfaces[candidate.metadata.name];
        if (!project.package_cache.empty()) {
            source_root = package_source_directory(project.package_cache / "inputs", candidate.metadata.name);
        } else if (!materialize_package_source(project, candidate.metadata, candidate.metadata_path, source_root)) {
            return false;
        }
        if (!import_package_targets(project, candidate.metadata, source_root, candidate.metadata_path, interface_info)) {
            return false;
        }
    }
    return resolve_and_validate_project_dependencies(project, interfaces);
}

auto prepare_package_outputs(const ProjectConfig& project, const PackageOptions& options) -> bool;

auto prepare_project_packages(ProjectConfig& project, PackageResolutionMode mode = PackageResolutionMode::UseLock,
    std::string_view update_package = {}, const PackageOptions& options = {}) -> bool {
    const auto lock_path = project.root / LockFileName;
    DependenciesConfig dependencies;
    LockConfig lock;
    if (!load_package_inputs(project.root, dependencies, lock, mode)) {
        return false;
    }
    if (options.locked && !lock.present) {
        std::println("Error: --locked requires an existing bspm.lock");
        return false;
    }
    if (project.implicit_single_target) {
        for (auto& target : project.targets) {
            for (const auto& requirement : dependencies.requirements) {
                const auto dependency = "@" + requirement.name;
                if (std::ranges::find(target.dependencies, dependency) == target.dependencies.end()) {
                    target.dependencies.push_back(dependency);
                }
            }
        }
    }

    const bool verify_empty_lock = mode == PackageResolutionMode::UseLock && lock.present && lock.packages.empty();
    if (dependencies.requirements.empty() && !verify_empty_lock) {
        if (mode == PackageResolutionMode::UpdatePackage) {
            std::println("Error: '{}' is not a direct requirement in bspm.manifest", update_package);
            return false;
        }
        if (mode == PackageResolutionMode::UseLock && lock.present) {
            std::println("Error: bspm.lock contains packages, but the project has no requirements");
            return false;
        }
        if (!resolve_and_validate_project_dependencies(project, {})) {
            return false;
        }
        if (lock.present && mode != PackageResolutionMode::UseLock) {
            if (!lock_is_unchanged(lock_path, lock)) {
                std::println("Error: bspm.lock changed while resolving");
                return false;
            }
            std::error_code remove_ec;
            fs::remove(lock_path, remove_ec);
            if (remove_ec) {
                std::println("Error: couldn't remove obsolete lockfile '{}': {}", lock_path.string(), remove_ec.message());
                return false;
            }
        }
        return true;
    }

    const bool pinned = mode == PackageResolutionMode::UseLock && lock.present;
    const auto cache = pinned ? package_cache_path(project, lock.entries, lock.layout) : fs::path {};
    const auto configured = dependencies.registry.empty() ? fs::path {} : project.root / dependencies.registry;
    std::error_code ec;
    const bool local = !configured.empty() && fs::is_directory(configured, ec);
    const bool snapshot = pinned && options.registry.empty() && !local && fs::exists(cache, ec)
        && (options.offline || lock.registry_revision.empty());
    RegistryIndex registry;
    std::string revision;
    if (snapshot) {
        if (!verify_package_snapshot(cache) || !load_registry_index(cache / "inputs" / "registry", registry)) {
            std::println("Error: missing verified installation. Run 'bspm install' for this project first.");
            return false;
        }
        revision = lock.registry_revision;
    } else if (!options.registry.empty() || options.offline || local || (pinned && lock.registry_revision.empty())) {
        auto path = options.registry.empty() ? configured : options.registry;
        if (options.registry.empty() && !local) {
            path = project.root / ".bspm" / "registry";
            if (!pinned || lock.registry_revision.empty() || !fs::is_directory(path, ec)) {
                std::println("Error: no local registry available. Supply --registry or a pinned offline cache.");
                return false;
            }
        }
        if (!load_registry_index(path, registry)) {
            return false;
        }
        if ((!pinned || !lock.registry_revision.empty()) && package_file_type(registry.root / ".git") != fs::file_type::not_found
            && !git_repository_revision(registry.root, revision)) {
            std::println("Error: cannot identify registry revision");
            return false;
        }
        if ((pinned || mode == PackageResolutionMode::ReconcileLock) && !lock.registry_revision.empty()
            && !git_revisions_equal(revision, lock.registry_revision)) {
            std::println("Error: bspm.lock requires registry revision {}", lock.registry_revision);
            return false;
        }
        if (lock.layout == LockLayout::GitV1 && revision.empty()) {
            std::println("Error: a Git format 1 lock requires a Git registry");
            return false;
        }
    } else {
        std::string registry_source;
        const auto pin = pinned || mode == PackageResolutionMode::ReconcileLock
            ? std::string_view { lock.registry_revision } : std::string_view {};
        if (!materialize_registry(project, dependencies.registry, pin, registry.root, registry_source, revision, registry.name)
            || !parse_registry_baseline(registry.root, registry.baseline)) {
            return false;
        }
    }

    PackageSolution solution;
    if (!resolve_package_graph(registry, dependencies, lock, mode, update_package, solution)
        || (pinned && !verify_lock_entries(dependencies, registry, revision, solution, lock))
        || (!snapshot && !check_registry_tree(registry, revision, solution))) {
        return false;
    }
    LockEntries entries;
    if (!pinned && !make_lock_entries(dependencies, registry, revision, solution, lock.layout, entries)) {
        return false;
    }
    project.package_cache = pinned ? cache : package_cache_path(project, entries, lock.layout);
    if (!snapshot && !restore_package_inputs(project, registry, solution, options)) {
        return false;
    }
    if (!import_package_solution(project, solution)) {
        return false;
    }
    if (options.prebuild && !prepare_package_outputs(project, options)) {
        return false;
    }
    return pinned || write_lock_config(lock_path, lock, entries);
}

auto build_option_views(const std::vector<std::string>& options) -> std::vector<std::string_view> {
    std::vector<std::string_view> views;
    views.reserve(options.size());
    for (const auto& option : options) {
        views.push_back(option);
    }
    return views;
}

auto shared_target_subdir(const ProjectConfig& project, const TargetConfig& target) -> std::string {
    // Check all local declarations, even when building or cleaning just one target.
    const auto source = project.root / target.path;
    const bool shared = std::ranges::any_of(project.targets, [&](const TargetConfig& other) {
        std::error_code ec;
        return !other.package && other.name != target.name && fs::equivalent(source, project.root / other.path, ec);
    });
    if (!shared) {
        return {};
    }

    // Keep one safe path component, distinct even on case-insensitive filesystems.
    std::string subdir = "target-";
    for (const unsigned char ch : target.name) {
        if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '_') {
            subdir += static_cast<char>(ch);
        } else {
            subdir += std::format("~{:02x}", ch);
        }
    }
    return subdir;
}

auto create_target_context(const ProjectConfig& project, const TargetConfig& target,
    std::span<const std::string_view> cli_options, Context& context) -> bool {
#if defined(_WIN32) || defined(_WIN64)
    context.output_name = "a.exe";
#else
    context.output_name = "a.out";
#endif
    auto common_options = build_option_views(target.common_build_options);
    auto config_options = build_option_views(target.build_options);
    if (!apply_build_options(context, common_options, "common options")) {
        return false;
    }
    if (!apply_build_options(context, config_options, "target options")) {
        return false;
    }
    if (!apply_build_options(context, cli_options, "command line")) {
        return false;
    }

    finalize_build_context(context);
    if (context.target == Target::HeaderOnly) {
        return true;
    }
    if (target.package && !project.package_cache.empty()) {
        PackageFingerprint id;
        id.add(target.name);
        context.package_output = project.package_cache / "out" / package_profile(context) / id.key();
    } else if (!target.package) {
        context.target_subdir = shared_target_subdir(project, target);
    }
    if (!context.package_output.empty() || !context.target_subdir.empty()) {
        const fs::path output = fs::path { context.output_name }.lexically_normal();
        if (output.has_root_path() || output.empty() || *output.begin() == "..") {
            std::println("Error: {} '{}' output must stay in its build directory",
                target.package ? "package" : "target", target.name);
            return false;
        }
    }
    return true;
}

auto collect_built_target_artifacts(const Context& context) -> BuiltTargetArtifacts {
    BuiltTargetArtifacts artifacts;
    artifacts.dry_run = context.dry_run;
    artifacts.compiler = context.compiler;
    artifacts.debug = context.debug;
    artifacts.target = context.target;
    if (context.target != Target::HeaderOnly) {
        artifacts.output_path = context.build_dir / context.output_name;
    }
    artifacts.import_sys_headers = context.import_sys_headers;
    artifacts.import_std_modules = context.import_std_modules;
    artifacts.public_flags = context.public_flags;
    artifacts.public_include_dirs = context.dependency_public_include_dirs;

    for (const auto& include_dir : context.public_include_dirs) {
        const auto absolute_include_dir = fs::absolute(target_relative_path(context, include_dir)).lexically_normal();
        if (std::find(std::begin(artifacts.public_include_dirs), std::end(artifacts.public_include_dirs),
                absolute_include_dir)
            == std::end(artifacts.public_include_dirs)) {
            artifacts.public_include_dirs.push_back(absolute_include_dir);
        }
    }

    for (const auto& unit : context.compile_units) {
        if (unit.is_importable_module_unit()) {
            artifacts.module_artifacts[unit.module_name] = module_artifact_path(context, unit.module_name);
        }
    }

    return artifacts;
}

auto shared_link_input_path(const BuiltTargetArtifacts& artifacts) -> fs::path {
    return shared_import_library_name(artifacts.output_path, artifacts.compiler);
}

auto append_unique_path(std::vector<fs::path>& paths, const fs::path& path) -> void {
    if (std::find(std::begin(paths), std::end(paths), path) == std::end(paths)) {
        paths.push_back(path);
    }
}

auto merge_dependency_artifacts(Context& context, const BuiltTargetArtifacts& artifacts) -> bool {
    if (artifacts.target != Target::HeaderOnly && context.target != Target::HeaderOnly
        && (artifacts.compiler != context.compiler || artifacts.debug != context.debug)) {
        std::println("Error: dependency artifacts were built with a different compiler profile");
        return false;
    }

    for (const auto& [module_name, artifact_path] : artifacts.module_artifacts) {
        if (auto existing = context.dependency_module_artifacts.find(module_name);
            existing != std::end(context.dependency_module_artifacts) && existing->second != artifact_path) {
            std::println("Error: dependency module '{}' is provided by more than one target", module_name);
            return false;
        }
        context.dependency_module_artifacts[module_name] = artifact_path;
    }

    context.dependency_import_sys_headers.insert(std::end(context.dependency_import_sys_headers),
        std::begin(artifacts.import_sys_headers), std::end(artifacts.import_sys_headers));
    context.dependency_import_std_modules.insert(std::end(context.dependency_import_std_modules),
        std::begin(artifacts.import_std_modules), std::end(artifacts.import_std_modules));

    auto inherit = [](auto& flags, const auto& requirements) {
        for (const auto& flag : requirements) {
            if (std::find(flags.begin(), flags.end(), flag) == flags.end()) {
                flags.push_back(flag);
            }
        }
    };
    inherit(context.public_flags.compile, artifacts.public_flags.compile);
    inherit(context.public_flags.link, artifacts.public_flags.link);
    inherit(context.public_flags.libraries, artifacts.public_flags.libraries);

    for (const auto& include_dir : artifacts.public_include_dirs) {
        append_unique_path(context.include_dirs, include_dir);
        append_unique_path(context.dependency_public_include_dirs, include_dir);
    }

    if (artifacts.target == Target::Lib) {
        append_unique_path(context.dependency_link_inputs, artifacts.output_path);
    } else if (artifacts.target == Target::Shared) {
        append_unique_path(context.dependency_link_inputs, shared_link_input_path(artifacts));
        append_unique_path(context.dependency_runtime_inputs, artifacts.output_path);
    }

    return true;
}

auto collect_target_dependency_artifacts(const ProjectConfig& project, const TargetConfig& target,
    const std::unordered_map<std::string, BuiltTargetArtifacts>& built_artifacts, Context& context) -> bool {
    // Reverse postorder puts every archive before its providers, including shared providers
    // in a diamond. Visit siblings backwards to preserve the declared order where possible.
    std::unordered_set<std::string> visited;
    std::vector<const BuiltTargetArtifacts*> order;
    std::function<bool(const TargetConfig&)> visit = [&](const TargetConfig& consumer) {
        for (auto it = consumer.dependencies.rbegin(); it != consumer.dependencies.rend(); ++it) {
            if (!visited.insert(*it).second) {
                continue;
            }
            const auto* dependency = find_target(project, *it);
            const auto artifacts = built_artifacts.find(*it);
            if (!dependency || artifacts == built_artifacts.end()) {
                std::println("Error: dependency target '{}' has not been built yet", *it);
                return false;
            }
            if (!visit(*dependency)) {
                return false;
            }
            order.push_back(&artifacts->second);
        }
        return true;
    };
    if (!visit(target)) {
        return false;
    }
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
        if (!merge_dependency_artifacts(context, **it)) {
            return false;
        }
    }
    return true;
}

auto collect_project_build_order(const ProjectConfig& project, std::span<const std::string_view> requested_targets,
    std::vector<const TargetConfig*>& order) -> bool {
    enum class VisitState { Visiting, Visited };
    std::unordered_map<std::string, VisitState> states;

    std::function<bool(const TargetConfig&)> visit = [&](const TargetConfig& target) {
        if (auto it = states.find(target.name); it != states.end()) {
            if (it->second == VisitState::Visiting) {
                std::println("Error: cyclic target dependency involving '{}'", target.name);
                return false;
            }
            return true;
        }

        states[target.name] = VisitState::Visiting;
        for (const auto& dependency_name : target.dependencies) {
            const auto* dependency = find_target(project, dependency_name);
            if (!dependency || !visit(*dependency)) {
                return false;
            }
        }

        states[target.name] = VisitState::Visited;
        order.push_back(&target);
        return true;
    };

    for (const auto& target_name : requested_targets) {
        const auto* target = find_target(project, target_name);
        if (!target) {
            std::println("Error: unknown target '{}'", target_name);
            return false;
        }
        if (!visit(*target)) {
            return false;
        }
    }

    return true;
}

using TargetArtifacts = std::unordered_map<std::string, BuiltTargetArtifacts>;

struct TargetOrder {
    std::vector<const TargetConfig*> targets;
    std::vector<std::string_view> roots;
    std::vector<std::string_view> package_options;
    std::size_t jobs { 1 };

    auto options_for(const TargetConfig& target, std::span<const std::string_view> cli_options) const
        -> std::span<const std::string_view> {
        return target.package && !package_options.empty() ? std::span { package_options } : cli_options;
    }
};

auto execute_target_order(const ProjectConfig& project, const TargetOrder& order,
    std::span<const std::string_view> cli_options, TargetArtifacts& built, bool plan_only = false, bool rebuild = false) -> bool {
    for (const auto* target : order.targets) {
        Context context;
        if (!create_target_context(project, *target, order.options_for(*target, cli_options), context)
            || !collect_target_dependency_artifacts(project, *target, built, context)) {
            return false;
        }
        const auto path = project.root / target->path;
        if (target->package && !order.package_options.empty()) {
            context.jobs = order.jobs;
        }
        if (plan_only) {
            if (!prepare_build_plan(context, path)) {
                return false;
            }
        } else if (!build_command(context, path, rebuild)) {
            std::println("Error: failed to build target '{}'", target->name);
            return false;
        }
        built[target->name] = collect_built_target_artifacts(context);
    }
    return true;
}

auto package_receipt(const TargetArtifacts& artifacts, std::string& receipt) -> bool {
    std::vector<fs::path> outputs;
    for (const auto& [name, target] : artifacts) {
        static_cast<void>(name);
        if (target.target == Target::HeaderOnly) {
            continue;
        }
        outputs.push_back(target.output_path);
        if (target.target == Target::Shared) {
            append_unique_path(outputs, shared_link_input_path(target));
        }
        for (const auto& [module_name, path] : target.module_artifacts) {
            static_cast<void>(module_name);
            outputs.push_back(path);
        }
    }
    std::sort(outputs.begin(), outputs.end());
    PackageFingerprint fingerprint;
    for (const auto& output : outputs) {
        fingerprint.add(output.generic_string());
        if (!fingerprint.file(output)) {
            return false;
        }
    }
    receipt = "format 1\noutputs " + fingerprint.key() + "\n";
    return true;
}

auto prepare_package_outputs(const ProjectConfig& project, const PackageOptions& options) -> bool {
    Context profile;
    if (!apply_build_options(profile, options.profile, "command line")) {
        return false;
    }
    const auto folder = project.package_cache / "out" / package_profile(profile);
    const auto path = folder / "installed.bspm";
    bool present = false;
    std::string saved, receipt;
    if (!read_text_file_if_present(path, present, saved)) {
        return false;
    }
    if (!present && !options.prebuild) {
        return true;
    }

    TargetOrder order;
    for (const auto& target : project.targets) {
        if (!target.package) {
            for (const auto& dependency : target.dependencies) {
                const auto* provider = find_target(project, dependency);
                if (provider && provider->package) {
                    order.roots.push_back(provider->name);
                }
            }
        }
    }
    if (!collect_project_build_order(project, order.roots, order.targets)) {
        return false;
    }
    TargetArtifacts artifacts;
    if (present && execute_target_order(project, order, options.profile, artifacts, true)
        && package_receipt(artifacts, receipt) && receipt == saved) {
        if (options.prebuild) {
            std::println("Using installed packages in '{}'", folder.string());
        }
        return true;
    }
    if (!options.prebuild) {
        std::println("Error: damaged package installation for profile '{}'. Run 'bspm install --prebuild' with matching options.",
            package_profile(profile));
        return false;
    }
    artifacts.clear();
    // Rebuild damaged outputs even when their timestamps look current.
    if (!execute_target_order(project, order, options.profile, artifacts, false, present)
        || !package_receipt(artifacts, receipt)) {
        std::println("Error: package prebuild failed for '{}'", folder.string());
        return false;
    }
    std::error_code ec;
    fs::create_directories(folder, ec);
    return !ec && write_text_file_atomically(path, receipt, "package receipt");
}

auto plan_project(ProjectConfig& project, std::span<const std::string_view> requested_targets,
    std::span<const std::string_view> cli_options, std::vector<TargetOrder>& orders) -> bool {
    PackageOptions options;
    options.locked = std::ranges::find(cli_options, LockedOptTag) != cli_options.end();
    options.offline = std::ranges::find(cli_options, OfflineOptTag) != cli_options.end();
    if (!prepare_project_packages(project, PackageResolutionMode::UseLock, {}, options)) {
        return false;
    }
    if (project.package_cache.empty()) {
        return collect_project_build_order(project, requested_targets, orders.emplace_back().targets);
    }

    // Only the effective compiler and mode select package artifacts. Application
    // flags, source filters, target types and output names stay with local targets.
    for (const auto name : requested_targets) {
        const auto* target = find_target(project, name);
        Context consumer;
        if (!target) {
            std::println("Error: unknown target '{}'", name);
            return false;
        }
        if (!create_target_context(project, *target, cli_options, consumer)) {
            return false;
        }
        options.profile = { CompilerOptTag, compiler_build_name(consumer), consumer.debug ? DebugOptTag : ReleaseOptTag };
        auto group = std::ranges::find(orders, options.profile, &TargetOrder::package_options);
        if (group == orders.end()) {
            orders.emplace_back().package_options = options.profile;
            group = std::prev(orders.end());
            group->jobs = consumer.jobs;
        }
        group->roots.push_back(name);
    }
    for (auto& order : orders) {
        if (!collect_project_build_order(project, order.roots, order.targets)) {
            return false;
        }
        if (std::ranges::any_of(order.targets, &TargetConfig::package)) {
            options.profile = order.package_options;
            if (!prepare_package_outputs(project, options)) {
                return false;
            }
        }
        for (const auto flag : { DryRunOptTag, VerboseOptTag, ExplainOptTag }) {
            if (std::ranges::find(cli_options, flag) != cli_options.end()) {
                order.package_options.push_back(flag);
            }
        }
    }
    return true;
}

auto build_project(const ProjectConfig& source_project, std::span<const std::string_view> requested_targets,
    std::span<const std::string_view> cli_options, TargetArtifacts* outputs = nullptr) -> bool {
    ProjectConfig project = source_project;
    std::vector<TargetOrder> orders;
    if (!plan_project(project, requested_targets, cli_options, orders)) {
        return false;
    }
    for (const auto& order : orders) {
        TargetArtifacts built;
        if (!execute_target_order(project, order, cli_options, built)) {
            return false;
        }
        if (outputs) {
            outputs->merge(built);
        }
    }
    return true;
}

auto graph_command(Context& context, fs::path dir, std::string_view target_name = {}) -> bool {
    if (!prepare_build_plan(context, dir)) {
        return false;
    }

    print_build_graph(context, target_name);
    return true;
}

auto graph_project(const ProjectConfig& source_project, std::span<const std::string_view> requested_targets,
    std::span<const std::string_view> cli_options) -> bool {
    ProjectConfig project = source_project;
    std::vector<TargetOrder> orders;
    if (!plan_project(project, requested_targets, cli_options, orders)) {
        return false;
    }

    std::println("project: {}", project.name.empty() ? project.root.filename().string() : project.name);
    std::println("root: {}", project.root.string());
    for (const auto& order : orders) {
        std::print("target order:");
        for (const auto* target : order.targets) {
            std::print(" {}", target->name);
        }
        std::println("");

        TargetArtifacts planned_artifacts;
        std::unordered_map<fs::path, std::string_view> providers;
        for (const auto* target : order.targets) {
            Context target_context;
            if (!create_target_context(project, *target, order.options_for(*target, cli_options), target_context)
                || !collect_target_dependency_artifacts(project, *target, planned_artifacts, target_context)) {
                return false;
            }

            if (!target->dependencies.empty()) {
                std::print("depends({}):", target->name);
                for (const auto& dependency : target->dependencies) {
                    std::print(" {}", dependency);
                }
                std::println("");
            }

            if (!graph_command(target_context, project.root / target->path, target->name)) {
                return false;
            }
            for (const auto& [name, path] : ordered_dependency_module_artifacts(target_context)) {
                std::println("module provider: {} from {}", name, providers.at(path));
            }
            auto& artifacts = planned_artifacts[target->name];
            artifacts = collect_built_target_artifacts(target_context);
            for (const auto& [name, path] : artifacts.module_artifacts) {
                providers.emplace(path, target->name);
            }
        }
    }
    return true;
}

auto compile_commands_command(
    Context& context, fs::path dir, std::vector<CompileCommandEntry>& entries) -> bool {
    if (!prepare_build_plan(context, dir)) {
        return false;
    }

    return append_compile_commands(context, entries);
}

auto write_single_target_compile_commands(Context& context, fs::path dir) -> bool {
    std::vector<CompileCommandEntry> entries;
    if (!compile_commands_command(context, dir, entries)) {
        return false;
    }

    return write_compile_commands(context.source_dir / "compile_commands.json", entries);
}

auto compile_commands_project(const ProjectConfig& source_project, std::span<const std::string_view> requested_targets,
    std::span<const std::string_view> cli_options) -> bool {
    ProjectConfig project = source_project;
    std::vector<TargetOrder> orders;
    if (!plan_project(project, requested_targets, cli_options, orders)) {
        return false;
    }

    std::vector<CompileCommandEntry> entries;

    for (const auto& order : orders) {
        TargetArtifacts planned_artifacts;
        for (const auto* target : order.targets) {
            Context target_context;
            if (!create_target_context(project, *target, order.options_for(*target, cli_options), target_context)) {
                return false;
            }
            if (!collect_target_dependency_artifacts(project, *target, planned_artifacts, target_context)) {
                return false;
            }
            if (!compile_commands_command(target_context, project.root / target->path, entries)) {
                return false;
            }
            planned_artifacts[target->name] = collect_built_target_artifacts(target_context);
        }
    }
    return write_compile_commands(project.root / "compile_commands.json", entries);
}

auto create_configured_target_context(
    const ProjectConfig& project, const TargetConfig& target, bool verbose, Context& context) -> bool {
    if (!create_target_context(project, target, {}, context)) {
        return false;
    }
    context.verbose = verbose;
    return true;
}

auto run_project_target(const ProjectConfig& project, std::string_view target_name, bool verbose) -> bool {
    const auto* target = find_target(project, target_name);
    if (!target) {
        std::println("Error: unknown target '{}'", target_name);
        return false;
    }

    Context target_context;
    if (!create_configured_target_context(project, *target, verbose, target_context)) {
        return false;
    }

    return run_command(target_context, project.root / target->path, target->name);
}

auto clean_project_targets(const ProjectConfig& project, std::span<const std::string_view> target_names, bool verbose)
    -> bool {
    for (const auto& target_name : target_names) {
        const auto* target = find_target(project, target_name);
        if (!target) {
            std::println("Error: unknown target '{}'", target_name);
            return false;
        }

        Context target_context;
        if (!create_configured_target_context(project, *target, verbose, target_context)) {
            return false;
        }
        if (!clean_command(target_context, project.root / target->path)) {
            return false;
        }
    }

    return true;
}

auto load_project_config_if_present(ProjectConfig& project, bool& present, fs::path root = fs::current_path()) -> bool {
    const auto config_path = fs::absolute(root) / "bspm.build";
    std::error_code ec;
    if (!fs::is_regular_file(config_path, ec) || fs::file_size(config_path, ec) == 0) {
        present = false;
        return false;
    }

    present = true;
    return parse_project_config(config_path, project);
}

auto test_command(int argc, char* argv[]) -> bool {
    fs::path root;
    std::string_view selected;
    std::vector<std::string_view> options;
    for (int i = 2; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == ChangeDirectoryOptTag || arg == CompilerOptTag || arg == JobsOptTag || arg == LongJobsOptTag) {
            if (i + 1 == argc || is_option_argument(argv[i + 1]) || !*argv[i + 1]) {
                std::println("Error: '{}' requires a value", arg);
                return false;
            }
            if (arg == ChangeDirectoryOptTag) {
                if (!root.empty()) {
                    std::println("Error: duplicate -C");
                    return false;
                }
                root = argv[++i];
            } else {
                options.push_back(arg);
                options.push_back(argv[++i]);
            }
        } else if (arg == DebugOptTag || arg == ReleaseOptTag || arg == VerboseOptTag
            || arg == LockedOptTag || arg == OfflineOptTag) {
            options.push_back(arg);
        } else if (!arg.empty() && !is_option_argument(arg) && selected.empty()) {
            selected = arg;
        } else {
            std::println("Error: unexpected argument '{}' for bspm test", arg);
            return false;
        }
    }

    ProjectConfig project;
    bool present = false;
    if (!load_project_config_if_present(project, present, root.empty() ? fs::current_path() : root)) {
        if (!present) {
            std::println("Error: bspm test requires a bspm.build file with --test targets");
        }
        return false;
    }

    // Select local tests before package targets are added to the build graph.
    std::vector<std::string_view> names;
    for (const auto& target : project.targets) {
        if (target.test && (selected.empty() || selected == target.name)) {
            names.push_back(target.name);
        }
    }
    if (names.empty()) {
        if (selected.empty()) {
            std::println("Error: no --test targets in bspm.build");
        } else {
            std::println("Error: '{}' is not a declared --test target", selected);
        }
        return false;
    }

    ScopedCurrentPath current_path { project.root };
    TargetArtifacts built;
    if (!build_project(project, names, options, &built)) {
        return false;
    }
    for (const auto& [name, artifact] : built) {
        if (artifact.dry_run) {
            std::println("Error: bspm test cannot run with --dry-run on target '{}'", name);
            return false;
        }
    }

    const bool verbose = std::ranges::find(options, VerboseOptTag) != options.end();
    std::size_t failed = 0;
    for (const auto name : names) {
        const auto& executable = built.at(std::string { name }).output_path;
        std::error_code ec;
        if (!fs::is_regular_file(executable, ec)) {
            std::println("[fail] {}: missing executable '{}'", name, executable.string());
            ++failed;
            continue;
        }
        std::println("[run] {}", name);
        if (verbose) {
            std::println("command: {}", executable.string());
        }
        std::fflush(stdout);
        const int status = spawn_process(executable.string(), {});
        if (status != 0) {
            std::println("[fail] {} ({}): exit code {}", name, executable.string(), status);
            ++failed;
        } else {
            std::println("[pass] {}", name);
        }
    }
    std::println("{} passed, {} failed", names.size() - failed, failed);
    return failed == 0;
}

auto create_implicit_project(const fs::path& root, ProjectConfig& project) -> bool {
    const auto absolute_root = fs::absolute(root).lexically_normal();
    std::error_code ec;
    if (!fs::is_directory(absolute_root, ec)) {
        std::println("Error: '{}' is not a project directory", absolute_root.string());
        return false;
    }

    project = {};
    project.name = project_name_for(absolute_root);
    project.default_target = "app";
    project.root = absolute_root;
    project.implicit_single_target = true;

    TargetConfig target;
    target.name = project.default_target;
    target.path = ".";
    target.build_options = { std::string { ExcludeOptTag }, ".bspm" };
    project.targets.push_back(std::move(target));
    return true;
}

auto package_inputs_present(const fs::path& root) -> bool {
    for (const auto name : { RetiredDepsFileName, ManifestFileName, LegacyDependenciesFileName, LockFileName }) {
        if (package_file_type(root / name) != fs::file_type::not_found) {
            return true;
        }
    }
    return false;
}

auto project_target_names(const ProjectConfig& project) -> std::vector<std::string_view> {
    std::vector<std::string_view> names;
    names.reserve(project.targets.size());
    for (const auto& target : project.targets) {
        names.push_back(target.name);
    }
    return names;
}

auto has_project_target(const ProjectConfig& project, std::string_view name) -> bool {
    return find_target(project, name) != nullptr;
}

auto contains_option(std::span<const std::string_view> options, std::string_view option) -> bool {
    return std::find(std::begin(options), std::end(options), option) != std::end(options);
}

auto restore_dependency_manifest(const fs::path& path, bool was_present, std::string_view contents) -> bool {
    if (was_present) {
        return write_text_file_atomically(path, contents, "dependency manifest");
    }

    std::error_code ec;
    fs::remove(path, ec);
    if (ec) {
        std::println("Error: couldn't roll back dependency manifest '{}': {}", path.string(), ec.message());
        return false;
    }
    return true;
}

auto remove_dependency_requirement(std::string_view contents, std::string_view package,
    std::string& updated_contents, bool& removed) -> bool {
    removed = false;
    updated_contents.clear();
    updated_contents.reserve(contents.size());

    std::size_t cursor = 0;
    std::size_t physical_line_number = 0;
    while (cursor < contents.size()) {
        const auto logical_start = cursor;
        const auto logical_line_number = physical_line_number + 1;
        std::string logical_line;
        bool continued = false;
        do {
            const auto newline = contents.find('\n', cursor);
            const auto line_end = newline == std::string_view::npos ? contents.size() : newline;
            const auto physical_line = contents.substr(cursor, line_end - cursor);
            cursor = newline == std::string_view::npos ? contents.size() : newline + 1;
            ++physical_line_number;

            const auto continuation = config_continuation_position(physical_line);
            continued = continuation != std::string_view::npos;
            if (continued) {
                logical_line.append(physical_line.substr(0, continuation));
                logical_line.push_back(' ');
                if (cursor >= contents.size()) {
                    std::println("Error: bspm.manifest line {} ends with a continuation", logical_line_number);
                    return false;
                }
            } else {
                logical_line.append(physical_line);
            }
        } while (continued);

        bool ok = true;
        const auto tokens = tokenize_config_line(logical_line, logical_line_number, "bspm.manifest", ok);
        if (!ok) {
            return false;
        }
        const bool matches = tokens.size() >= 2 && tokens[0] == "require" && tokens[1] == package;
        if (matches) {
            removed = true;
        } else {
            updated_contents.append(contents.substr(logical_start, cursor - logical_start));
        }
    }
    return true;
}

auto add_project_dependency(ProjectConfig& project, std::string_view package, std::string_view version) -> bool {
    const auto path = project.root / ManifestFileName;
    DependenciesConfig dependencies;
    LockConfig lock;
    if (!load_package_inputs(project.root, dependencies, lock)) {
        return false;
    }
    if (package == dependencies.name || (dependencies.name.empty() && package == default_package_name(project.root))) {
        std::println("Error: bspm.manifest package '{}' cannot depend on itself", package);
        return false;
    }
    if (std::any_of(dependencies.requirements.begin(), dependencies.requirements.end(),
            [&](const auto& requirement) { return requirement.name == package; })) {
        std::println("Error: package '{}' is already a direct requirement", package);
        return false;
    }

    bool manifest_was_present = false;
    std::string original_contents;
    if (!read_text_file_if_present(path, manifest_was_present, original_contents)) {
        return false;
    }
    std::string updated_contents = manifest_was_present ? original_contents : default_manifest(project.root);
    const std::string_view newline = original_contents.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    if (!updated_contents.empty() && updated_contents.back() != '\n') {
        updated_contents += newline;
    }
    updated_contents += "require ";
    updated_contents += package;
    if (!version.empty()) {
        updated_contents.push_back(' ');
        updated_contents += version;
    }
    updated_contents += newline;

    if (!write_text_file_atomically(path, updated_contents, "dependency manifest")) {
        return false;
    }
    if (prepare_project_packages(project, PackageResolutionMode::UpdatePackage, package)) {
        return true;
    }
    if (!restore_dependency_manifest(path, manifest_was_present, original_contents)) {
        std::println("Error: dependency resolution failed and bspm.manifest could not be restored");
    }
    return false;
}

auto remove_project_dependency(ProjectConfig& project, std::string_view package) -> bool {
    const auto path = project.root / ManifestFileName;
    DependenciesConfig dependencies;
    LockConfig lock;
    if (!load_package_inputs(project.root, dependencies, lock)) {
        return false;
    }
    if (std::none_of(dependencies.requirements.begin(), dependencies.requirements.end(),
            [&](const auto& requirement) { return requirement.name == package; })) {
        std::println("Error: package '{}' is not a direct requirement", package);
        return false;
    }

    bool manifest_was_present = false;
    std::string original_contents;
    if (!read_text_file_if_present(path, manifest_was_present, original_contents)) {
        return false;
    }
    std::string updated_contents;
    bool removed = false;
    if (!remove_dependency_requirement(original_contents, package, updated_contents, removed)) {
        return false;
    }
    if (!removed) {
        std::println("Error: couldn't locate package '{}' in bspm.manifest", package);
        return false;
    }

    if (!write_text_file_atomically(path, updated_contents, "dependency manifest")) {
        return false;
    }
    if (prepare_project_packages(project, PackageResolutionMode::ReconcileLock)) {
        return true;
    }
    if (!restore_dependency_manifest(path, manifest_was_present, original_contents)) {
        std::println("Error: dependency resolution failed and bspm.manifest could not be restored");
    }
    return false;
}

struct DependencyCommandConfiguration {
    PackageOptions packages;
    fs::path project_root { fs::current_path() };
    std::string package;
    std::string version;
};

auto parse_dependency_command_configuration(
    std::string_view command, int argc, char* argv[], DependencyCommandConfiguration& configuration) -> bool {
    const bool accepts_package = command == UpdateTag || command == AddTag || command == RemoveTag
        || command == InfoTag;
    const bool accepts_query = command == SearchTag;
    const bool requires_package = command == AddTag || command == RemoveTag || command == InfoTag;
    const bool accepts_version = command == AddTag;
    bool saw_project_root = false;
    for (int index = 2; index < argc; ++index) {
        const std::string_view argument { argv[index] };
        if (command == InstallTag) {
            auto& packages = configuration.packages;
            if (argument == LockedOptTag || argument == OfflineOptTag || argument == "--prebuild") {
                auto& flag = argument == LockedOptTag ? packages.locked
                    : argument == OfflineOptTag ? packages.offline : packages.prebuild;
                if (flag) {
                    std::println("Error: duplicate install option '{}'", argument);
                    return false;
                }
                flag = true;
                continue;
            }
            if (argument == "--registry" || argument == "--source-dir" || argument == CompilerOptTag) {
                if (index + 1 == argc || !*argv[index + 1] || is_option_argument(argv[index + 1])) {
                    std::println("Error: expected value after '{}'", argument);
                    return false;
                }
                const std::string_view value { argv[++index] };
                if (argument == CompilerOptTag) {
                    packages.profile.insert(packages.profile.end(), { argument, value });
                } else {
                    auto& path = argument == "--registry" ? packages.registry : packages.mirrors;
                    if (!path.empty()) {
                        std::println("Error: duplicate option '{}'", argument);
                        return false;
                    }
                    path = fs::absolute(value).lexically_normal();
                }
                continue;
            }
            if (argument == DebugOptTag || argument == ReleaseOptTag || argument == VerboseOptTag) {
                packages.profile.push_back(argument);
                continue;
            }
            if (!is_option_argument(argument) && !argument.empty() && !saw_project_root) {
                configuration.project_root = argument;
                saw_project_root = true;
                continue;
            }
        }
        if (argument == ChangeDirectoryOptTag) {
            if (saw_project_root || index + 1 >= argc || is_option_argument(argv[index + 1]) || !*argv[index + 1]) {
                std::println("Error: {} expects one '-C <project-dir>' option", command);
                return false;
            }
            configuration.project_root = argv[++index];
            saw_project_root = true;
            continue;
        }
        if (argument.starts_with('-')) {
            std::println("Error: Invalid option '{}' for {} command", argument, command);
            return false;
        }
        if (accepts_package && configuration.package.empty() && valid_package_name(argument)) {
            configuration.package = argument;
            continue;
        }
        if (accepts_query && configuration.package.empty()) {
            configuration.package = argument;
            continue;
        }
        if (accepts_version && configuration.version.empty() && !configuration.package.empty()) {
            VersionConstraint constraint;
            if (!parse_version_constraint(argument, constraint)) {
                std::println("Error: invalid package constraint '{}'", argument);
                return false;
            }
            configuration.version = argument;
            continue;
        }
        {
            std::println("Error: Invalid argument '{}' for {} command", argument, command);
            return false;
        }
    }
    if (requires_package && configuration.package.empty()) {
        std::println("Error: {} expects a package name", command);
        return false;
    }
    return true;
}

auto load_dependency_project(const fs::path& root, ProjectConfig& project) -> bool {
    bool present = false;
    if (!load_project_config_if_present(project, present, root)) {
        if (present) {
            return false;
        }
        return create_implicit_project(root, project);
    }
    return true;
}

struct RegistryInspection {
    std::string name;
    DependenciesConfig dependencies;
    LockConfig lock;
    fs::path root;
    std::string source;
    std::string revision;
    std::unordered_map<std::string, std::string> baseline;
};

auto load_registry_inspection(const ProjectConfig& project, RegistryInspection& inspection) -> bool {
    if (!load_package_inputs(project.root, inspection.dependencies, inspection.lock)) {
        return false;
    }
    if (!materialize_registry(project, inspection.dependencies.registry, {}, inspection.root, inspection.source,
            inspection.revision, inspection.name)) {
        return false;
    }
    return parse_registry_baseline(inspection.root, inspection.baseline);
}

auto registry_package_names(const fs::path& registry_root, std::vector<std::string>& names) -> bool {
    names.clear();
    const auto packages_root = registry_root / "packages";
    std::error_code ec;
    if (!fs::is_directory(packages_root, ec)) {
        if (ec) {
            std::println("Error: couldn't inspect registry packages '{}': {}", packages_root.string(), ec.message());
            return false;
        }
        return true;
    }

    for (fs::recursive_directory_iterator it {
             packages_root, fs::directory_options::skip_permission_denied, ec }, end;
        !ec && it != end; it.increment(ec)) {
        std::error_code entry_ec;
        if (!it->is_regular_file(entry_ec) || it->path().filename() != "bspm.package") {
            continue;
        }

        const auto version_root = it->path().parent_path();
        SemanticVersion version;
        if (!parse_semantic_version(version_root.filename().string(), version)) {
            continue;
        }
        std::error_code relative_ec;
        const auto relative_package = fs::relative(version_root.parent_path(), packages_root, relative_ec);
        if (relative_ec) {
            std::println("Error: couldn't inspect registry package '{}': {}", it->path().string(),
                relative_ec.message());
            return false;
        }
        const auto name = relative_package.generic_string();
        if (valid_package_name(name)) {
            names.push_back(name);
        }
    }
    if (ec) {
        std::println("Error: couldn't inspect registry packages '{}': {}", packages_root.string(), ec.message());
        return false;
    }

    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    return true;
}

auto case_insensitive_contains(std::string_view text, std::string_view query) -> bool {
    std::string folded_text { text };
    std::string folded_query { query };
    const auto fold = [](char ch) { return static_cast<char>(std::tolower(static_cast<unsigned char>(ch))); };
    std::transform(folded_text.begin(), folded_text.end(), folded_text.begin(), fold);
    std::transform(folded_query.begin(), folded_query.end(), folded_query.begin(), fold);
    return folded_text.find(folded_query) != std::string::npos;
}

auto latest_registry_candidate(const std::vector<RegistryPackageCandidate>& candidates)
    -> const RegistryPackageCandidate* {
    const auto stable = std::find_if(candidates.begin(), candidates.end(), [](const auto& candidate) {
        return candidate.semantic_version.prerelease.empty();
    });
    if (stable != candidates.end()) {
        return &*stable;
    }
    return candidates.empty() ? nullptr : &candidates.front();
}

auto search_packages_command(const ProjectConfig& project, std::string_view query) -> bool {
    RegistryInspection inspection;
    if (!load_registry_inspection(project, inspection)) {
        return false;
    }

    std::vector<std::string> names;
    if (!registry_package_names(inspection.root, names)) {
        return false;
    }

    std::println("registry: {}", inspection.source);
    std::println("PACKAGE\tBASELINE\tLATEST\tLOCKED");
    std::size_t matches = 0;
    for (const auto& name : names) {
        if (!case_insensitive_contains(name, query)) {
            continue;
        }
        std::vector<RegistryPackageCandidate> candidates;
        if (!load_registry_package_candidates(inspection.root, name, candidates)) {
            return false;
        }
        const auto* latest = latest_registry_candidate(candidates);
        const auto baseline = inspection.baseline.find(name);
        const auto locked = inspection.lock.packages.find(name);
        std::println("{}\t{}\t{}\t{}", name,
            baseline == inspection.baseline.end() ? "-" : baseline->second,
            latest ? package_reference(*latest) : "-",
            locked == inspection.lock.packages.end() ? "-" : locked->second.reference);
        ++matches;
    }
    if (matches == 0) {
        std::println("No packages match '{}'.", query);
    }
    return true;
}

auto info_package_command(const ProjectConfig& project, std::string_view package) -> bool {
    RegistryInspection inspection;
    if (!load_registry_inspection(project, inspection)) {
        return false;
    }

    std::vector<RegistryPackageCandidate> candidates;
    if (!load_registry_package_candidates(inspection.root, package, candidates)) {
        return false;
    }
    if (candidates.empty()) {
        std::println("Error: package '{}' was not found in registry '{}'", package, inspection.source);
        return false;
    }

    const auto* latest = latest_registry_candidate(candidates);
    const auto baseline = inspection.baseline.find(std::string { package });
    const auto locked = inspection.lock.packages.find(std::string { package });
    std::println("package: {}", package);
    std::println("registry: {}", inspection.source);
    std::println("baseline: {}", baseline == inspection.baseline.end() ? "-" : baseline->second);
    std::println("latest: {}", latest ? package_reference(*latest) : "-");
    std::println("locked: {}", locked == inspection.lock.packages.end() ? "-" : locked->second.reference);
    std::println("versions:");
    for (const auto& candidate : candidates) {
        const auto reference = package_reference(candidate);
        std::print("  {}", reference);
        if (latest == &candidate) {
            std::print(" [latest]");
        }
        if (baseline != inspection.baseline.end() && baseline->second == reference) {
            std::print(" [baseline]");
        }
        if (locked != inspection.lock.packages.end() && locked->second.reference == reference) {
            std::print(" [locked]");
        }
        std::println("");
        std::println("    source: {} {}", candidate.metadata.source_kind, candidate.metadata.source);
        std::println("    source-revision: {}", candidate.metadata.source_revision);
        std::println("    build: {} {}", candidate.metadata.build_location,
            candidate.metadata.build_manifest.generic_string());
        std::println("    default-target: {}", candidate.metadata.default_target.empty()
                ? "<build recipe default>"
                : candidate.metadata.default_target);
        if (candidate.metadata.export_targets.empty()) {
            std::println("    export-targets: <all build recipe targets>");
        } else {
            std::print("    export-targets:");
            for (const auto& target : candidate.metadata.export_targets) {
                std::print(" {}", target);
            }
            std::println("");
        }
        if (candidate.metadata.requirements.empty()) {
            std::println("    requires: <none>");
        } else {
            std::println("    requires:");
            for (const auto& requirement : candidate.metadata.requirements) {
                std::println("      {} {}", requirement.name,
                    requirement.version.empty() ? "<registry baseline>" : requirement.version);
            }
        }
    }
    return true;
}

struct OutdatedPackageRow {
    std::string name;
    std::string current;
    std::string compatible;
    std::string latest;
    std::string constraint;
};

auto outdated_packages_command(ProjectConfig project) -> bool {
    DependenciesConfig dependencies;
    LockConfig lock;
    if (!load_package_inputs(project.root, dependencies, lock)) {
        return false;
    }
    if (dependencies.requirements.empty()) {
        std::println("No dependencies are declared in bspm.manifest.");
        return true;
    }
    if (!lock.present) {
        std::println("Error: bspm.lock is missing; run 'bspm install' first");
        return false;
    }

    RegistryIndex registry;
    std::string source, revision;
    PackageSolution snapshot;
    if (!materialize_registry(project, dependencies.registry, {}, registry.root, source, revision, registry.name)
        || !parse_registry_baseline(registry.root, registry.baseline)
        || !resolve_package_graph(registry, dependencies, lock, PackageResolutionMode::UpdateAll, {}, snapshot)) {
        return false;
    }

    std::unordered_map<std::string, std::string> direct_constraints;
    for (const auto& requirement : dependencies.requirements) {
        if (requirement.version.empty()) {
            const auto baseline = registry.baseline.find(requirement.name);
            direct_constraints[requirement.name] = baseline == registry.baseline.end()
                ? "baseline"
                : "baseline (" + baseline->second + ")";
        } else {
            direct_constraints[requirement.name] = requirement.version;
        }
    }

    std::vector<std::string> names;
    names.reserve(lock.packages.size() + snapshot.packages.size());
    for (const auto& [name, package] : lock.packages) {
        static_cast<void>(package);
        names.push_back(name);
    }
    for (const auto& [name, package] : snapshot.packages) {
        static_cast<void>(package);
        names.push_back(name);
    }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());

    std::vector<OutdatedPackageRow> rows;
    for (const auto& name : names) {
        const auto current_package = lock.packages.find(name);
        const auto compatible_package = snapshot.packages.find(name);
        const auto current = current_package == lock.packages.end() ? "-" : current_package->second.reference;
        const auto compatible
            = compatible_package == snapshot.packages.end() ? "-" : compatible_package->second.reference;

        std::vector<RegistryPackageCandidate> candidates;
        if (!load_registry_package_candidates(registry.root, name, candidates)) {
            return false;
        }
        const auto* latest_candidate = latest_registry_candidate(candidates);
        const auto latest = latest_candidate ? package_reference(*latest_candidate) : "-";
        if (current == latest && current == compatible) {
            continue;
        }

        const auto direct = direct_constraints.find(name);
        rows.push_back({
            .name = name,
            .current = current,
            .compatible = compatible,
            .latest = latest,
            .constraint = direct != direct_constraints.end()
                ? direct->second
                : compatible_package == snapshot.packages.end() ? "<not required>" : "<transitive>",
        });
    }

    if (rows.empty()) {
        std::println("All dependencies are up to date.");
        return true;
    }
    std::println("PACKAGE\tCURRENT\tCOMPATIBLE\tLATEST\tCONSTRAINT");
    for (const auto& row : rows) {
        std::println("{}\t{}\t{}\t{}\t{}", row.name, row.current, row.compatible, row.latest, row.constraint);
    }
    return true;
}

struct ValidationTemporaryRoot {
    fs::path path;

    ValidationTemporaryRoot(const ValidationTemporaryRoot&) = delete;
    auto operator=(const ValidationTemporaryRoot&) -> ValidationTemporaryRoot& = delete;
    ValidationTemporaryRoot() = default;

    ~ValidationTemporaryRoot() {
        if (path.empty()) {
            return;
        }
        std::error_code ec;
        fs::remove_all(path, ec);
#if defined(_WIN32)
        // Some Windows standard libraries stop at Git's read-only pack files.
        // Retry only inside our own scratch tree and skip redirected entries.
        if (ec) {
            for (fs::recursive_directory_iterator it { path, ec }, end; !ec && it != end; it.increment(ec)) {
                const auto attributes = GetFileAttributesW(it->path().c_str());
                if (attributes & FILE_ATTRIBUTE_REPARSE_POINT) {
                    it.disable_recursion_pending();
                } else if ((attributes & FILE_ATTRIBUTE_READONLY) && !(attributes & FILE_ATTRIBUTE_DIRECTORY)
                    && fs::hard_link_count(it->path(), ec) == 1) {
                    SetFileAttributesW(it->path().c_str(), attributes & ~FILE_ATTRIBUTE_READONLY);
                }
            }
            fs::remove_all(path, ec);
        }
#endif
        if (ec) {
            std::println("Warning: cannot remove temporary directory '{}': {}", path.string(), ec.message());
        }
    }
};

auto create_validation_temporary_root(ValidationTemporaryRoot& temporary) -> bool {
    std::error_code ec;
    const auto base = fs::temp_directory_path(ec);
    if (ec) {
        std::println("Error: couldn't locate the temporary directory: {}", ec.message());
        return false;
    }

    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    for (std::size_t attempt = 0; attempt < 16; ++attempt) {
        auto candidate = base / std::format("bspm-validation-{}-{}", nonce, attempt);
        ec.clear();
        if (fs::create_directory(candidate, ec)) {
            temporary.path = fs::absolute(candidate).lexically_normal();
            return true;
        }
        if (ec) {
            std::println("Error: couldn't create validation directory '{}': {}", candidate.string(), ec.message());
            return false;
        }
    }
    std::println("Error: couldn't create a unique validation directory under '{}'", base.string());
    return false;
}

auto package_metadata_path_from_argument(const fs::path& argument, fs::path& metadata_path) -> bool {
    metadata_path = fs::absolute(argument).lexically_normal();
    std::error_code ec;
    if (fs::is_directory(metadata_path, ec)) {
        metadata_path /= "bspm.package";
    }
    ec.clear();
    if (!fs::is_regular_file(metadata_path, ec) || metadata_path.filename() != "bspm.package") {
        std::println("Error: '{}' is not a bspm.package file or package version directory", argument.string());
        return false;
    }
    return true;
}

auto find_package_registry_root(const fs::path& metadata_path, fs::path& registry_root) -> bool {
    auto current = metadata_path.parent_path();
    while (!current.empty()) {
        std::error_code ec;
        if (fs::is_regular_file(current / "bspm.registry", ec)) {
            registry_root = current;
            return true;
        }
        const auto parent = current.parent_path();
        if (parent == current) {
            break;
        }
        current = parent;
    }
    std::println("Error: package '{}' is not inside a registry containing bspm.registry", metadata_path.string());
    return false;
}

auto validate_package_metadata_placement(const fs::path& registry_root, const fs::path& metadata_path,
    const PackageMetadata& metadata) -> bool {
    const auto expected_path = fs::absolute(
        registry_root / "packages" / fs::path { metadata.name } / metadata.version / "bspm.package")
                                   .lexically_normal();
    std::error_code ec;
    if (!fs::equivalent(metadata_path, expected_path, ec)) {
        std::println("Error: package metadata '{}' declares '{} {}' but must be stored at '{}'", metadata_path.string(),
            metadata.name, metadata.version, expected_path.string());
        return false;
    }
    return true;
}

// Keep comments, spacing, the UTF-8 BOM and line endings of the existing baseline.
auto prepare_baseline(const RegistryIndex& registry, const DependenciesConfig& manifest,
    const fs::path& output) -> bool {
    std::ifstream input { registry.root / "bspm.baseline", std::ios::binary };
    std::ofstream file { output, std::ios::binary };
    const auto pin = manifest.version + "#0";
    bool replaced = false;
    bool first = true;
    bool newline = true;
    std::string line;
    std::string ending = "\n";
    while (std::getline(input, line)) {
        const auto offset = first && line.starts_with("\xEF\xBB\xBF") ? 3u : 0u;
        first = false;
        std::istringstream fields { line.substr(offset) };
        std::string directive, name;
        if (fields >> std::quoted(directive) >> std::quoted(name) && directive == "package" && name == manifest.name) {
            fields >> std::ws;
            if (!fields.good() || replaced) {
                return false;
            }
            const auto pos = offset + static_cast<std::size_t>(fields.tellg());
            const auto end = line.find_first_of(" \t\r\v\f", pos);
            line.replace(pos, end - pos, pin);
            replaced = true;
        }
        file << line;
        newline = !input.eof();
        if (newline) {
            ending = line.ends_with('\r') ? "\r\n" : "\n";
            file << '\n';
        }
    }
    if (!replaced) {
        if (!newline) {
            file << ending;
        }
        file << "package " << manifest.name << ' ' << pin << ending;
    }
    file.close();
    return input.eof() && !input.bad() && file && replaced == registry.baseline.contains(manifest.name);
}

auto prepare_publish_recipe(const fs::path& path, std::string& recipe) -> bool {
    ProjectConfig author;
    bool present = false;
    if (package_file_type(path) != fs::file_type::regular || !parse_project_config(path, author)
        || !read_text_file_if_present(path, present, recipe) || !present || author.default_target.empty()) {
        std::println("Error: expected bspm.recipe with a default target at '{}'", path.string());
        return false;
    }

    return true;
}

auto validate_publish_inputs(const ProjectConfig& project, const TargetConfig& target, const fs::path& source) -> bool {
    Context context;
    if (!create_target_context(project, target, {}, context) || !target_is_library(context)
        || !fs::is_directory(target.path)) {
        std::println("Error: expected a library target in the pinned source tree for '{}'", target.name);
        return false;
    }
    context.source_dir = target.path;
    const auto inside = [&](const fs::path& path) {
        return !path.has_root_path() && path_is_within_or_equal(fs::weakly_canonical(target.path / path), source);
    };
    for (const auto& path : context.include_dirs) {
        if (!inside(path) || !fs::is_directory(target.path / path)) {
            std::println("Error: missing or invalid include directory '{}' for '{}'", path.string(), target.name);
            return false;
        }
    }
    if (context.target == Target::HeaderOnly) {
        return true;
    }
    for (const auto& path : context.source_filters) {
        if (!inside(path) || !path_is_within_or_equal(target.path / path, target.path)
            || (!fs::is_directory(target.path / path) && !is_source_file(path))) {
            std::println("Error: invalid source path '{}' for '{}'", path.string(), target.name);
            return false;
        }
    }
    std::vector<fs::directory_entry> entries;
    if (!collect_source_entries(context, entries) || entries.empty()) {
        std::println("Error: no usable sources for '{}' at the pinned commit", target.name);
        return false;
    }
    std::unordered_set<std::string> objects;
    for (const auto& entry : entries) {
        if (!objects.insert(object_path(context, entry.path()).generic_string()).second) {
            std::println("Error: duplicate object path for '{}'", entry.path().string());
            return false;
        }
    }
    return true;
}

auto validate_publish_entry(const fs::path& stage, const fs::path& metadata_path, const fs::path& repo,
    RegistryIndex& registry) -> bool {
    PackageMetadata metadata;
    if (!parse_package_metadata(metadata_path, metadata)
        || !validate_package_metadata_placement(stage, metadata_path, metadata)) {
        return false;
    }
    // Resolve the generated record itself, independent of the author's lockfile.
    DependenciesConfig requests;
    requests.name = metadata.name;
    requests.requirements = metadata.requirements;
    PackageSolution dependencies;
    if (!resolve_package_graph(registry, requests, {}, PackageResolutionMode::UpdateAll, {}, dependencies)) {
        return false;
    }
    PackageTargetInterfaces interfaces;
    for (const auto& candidate : dependencies.order) {
        const auto& dependency = candidate.metadata;
        if (dependency.build_location == "registry") {
            ProjectConfig recipe;
            if (!read_package_interface(dependency, candidate.metadata_path.parent_path(), recipe, interfaces[dependency.name])) {
                return false;
            }
        }
    }
    const auto source = stage / "source";
    const std::vector<std::string> check { "-c", "protocol.allow=never", "-C", path_arg(repo),
        "cat-file", "-e", metadata.source_revision + "^{commit}" };
    if (!fs::exists(repo / ".git") || !run_git(check) || !export_package_commit(repo, metadata, source)) {
        std::println("Error: cannot read pinned commit {} from '{}'", metadata.source_revision, repo.string());
        return false;
    }

    // Use the same recipe importer as install. Publishing stays local, so
    // dependency source checkouts are left to package and registry validate.
    ProjectConfig project;
    project.package_cache = stage;
    PackageTargetInterface published;
    std::string fingerprint;
    if (!snapshot_fingerprint(source, fingerprint)
        || !import_package_targets(project, metadata, source, metadata_path, published)
        || published.default_target.empty()) {
        return false;
    }
    for (auto& target : project.targets) {
        if (!validate_publish_inputs(project, target, source)) {
            return false;
        }
        for (const auto& edge : target.dependencies) {
            if (find_target(project, edge)) {
                continue;
            }
            const auto name = edge.starts_with('@') ? edge.substr(1) : edge.substr(0, edge.find("::"));
            if (!dependencies.packages.contains(name)
                || std::ranges::none_of(metadata.requirements, [&](const auto& r) { return r.name == name; })) {
                std::println("Error: target '{}' has undeclared dependency '{}'", target.name, edge);
                return false;
            }
            if (const auto it = interfaces.find(name); it != interfaces.end()) {
                const auto& exports = it->second;
                if (edge.starts_with('@') ? exports.default_target.empty() : !exports.exported_targets.contains(edge)) {
                    std::println("Error: package '{}' does not export '{}'", name, edge);
                    return false;
                }
            }
        }
        std::erase_if(target.dependencies, [&](const auto& edge) { return !find_target(project, edge); });
    }
    std::vector<const TargetConfig*> order;
    return collect_project_build_order(project, project_target_names(project), order);
}

auto publish_command(std::span<const std::string_view> args) -> bool {
    fs::path root, registry_dir, mirrors;
    std::string url, commit;
    bool baseline = false;
    bool dry_run = false;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const auto arg = args[i];
        auto take = [&](auto& value) {
            if (!value.empty() || i + 1 == args.size() || args[i + 1].empty() || is_option_argument(args[i + 1])) {
                return false;
            }
            value = args[++i];
            return true;
        };
        if (arg == "--baseline" && !baseline) {
            baseline = true;
        } else if (arg == "--dry-run" && !dry_run) {
            dry_run = true;
        } else if (!arg.empty() && !is_option_argument(arg) && root.empty()) {
            root = arg;
        } else if ((arg == ChangeDirectoryOptTag && take(root))
            || (arg == "--registry" && take(registry_dir)) || (arg == "--source-dir" && take(mirrors))
            || (arg == "--source" && take(url)) || (arg == "--source-revision" && take(commit))) {
            continue;
        } else {
            std::println("Error: invalid or duplicate publish option '{}'. See 'bspm help publish'.", arg);
            return false;
        }
    }
    if (registry_dir.empty() || !valid_git_revision(commit)) {
        std::println("Error: publish requires --registry <path> and --source-revision <40-digit Git commit ID>");
        return false;
    }
    const auto slash = url.find('/', 8);
    if (!url.starts_with("https://") || slash == std::string::npos || slash == 8 || slash + 1 == url.size()
        || url.find_first_of(" \t\r\n\v\f\\\"@?#") != std::string::npos) {
        std::println("Error: publish requires --source <https-url> without credentials, query or fragment");
        return false;
    }
    root = fs::canonical(root.empty() ? "." : root);
    DependenciesConfig manifest;
    if (!load_package_requirements(root, manifest, true) || manifest.name.empty()) {
        std::println("Error: publish requires bspm.manifest with package identity");
        return false;
    }

    // Reserve the writer slot before reading the baseline. A preview needs no
    // write access to the registry and never takes the writer's slot.
    registry_dir = fs::canonical(registry_dir);
    ValidationTemporaryRoot stage;
    if (dry_run) {
        if (!create_validation_temporary_root(stage)) {
            return false;
        }
        stage.path = fs::canonical(stage.path);
    } else {
        const auto scratch = registry_dir / ".bspm.publish.tmp";
        if (!fs::create_directory(scratch)) {
            std::println("Error: publish staging directory '{}' already exists", scratch.string());
            return false;
        }
        stage.path = scratch;
    }

    RegistryIndex registry;
    if (!load_registry_index(registry_dir, registry)) {
        return false;
    }
    const auto& name = manifest.name;
    const auto relative = fs::path { "packages" } / name / manifest.version;
    const auto destination = registry.root / relative;
    const auto directory = destination.parent_path();
    const auto baseline_path = registry.root / "bspm.baseline";
    if (fs::weakly_canonical(directory) != directory || fs::canonical(baseline_path) != baseline_path
        || package_file_type(baseline_path) != fs::file_type::regular) {
        std::println("Error: refusing to publish through a redirected registry path");
        return false;
    }
    if (package_file_type(destination) != fs::file_type::not_found) {
        std::println("Error: '{}' already exists. Publish a new version.", destination.string());
        return false;
    }

    if (const auto current = registry.baseline.find(name); current != registry.baseline.end()) {
        std::string version;
        std::size_t revision = 0;
        bool has_revision = false;
        if (exact_package_reference(current->second, version, revision, has_revision)
            && version == manifest.version && revision != 0) {
            std::println("Error: baseline already pins another revision of '{} {}'", name, version);
            return false;
        }
    }
    std::string recipe;
    if (!prepare_publish_recipe(root / "bspm.recipe", recipe)) {
        return false;
    }
    auto record = std::format("package {}\nversion {}\npackage-revision 0\n\nsource git {}\nsource-revision {}\n\n"
                              "build registry bspm.recipe\n", name, manifest.version, url, commit);
    for (const auto& request : manifest.requirements) {
        record += "require " + request.name;
        if (!request.version.empty()) {
            record += " " + request.version;
        }
        record += '\n';
    }

    const auto entry = stage.path / relative;
    const auto metadata_path = entry / "bspm.package";
    fs::create_directories(entry);
    const auto repo = mirrors.empty() ? root : fs::canonical(mirrors / name);
    if (!write_text_file_atomically(metadata_path, record, "package record")
        || !write_text_file_atomically(entry / "bspm.recipe", recipe, "build recipe")
        || !validate_publish_entry(stage.path, metadata_path, repo, registry)) {
        return false;
    }
    const auto updated = stage.path / "bspm.baseline";
    std::unordered_map<std::string, std::string> pins;
    if (baseline && (!prepare_baseline(registry, manifest, updated)
        || !parse_registry_baseline(stage.path, pins) || pins[name] != manifest.version + "#0")) {
        std::println("Error: cannot prepare updated baseline");
        return false;
    }

    if (dry_run) {
        std::println("Would publish '{}'\nbspm.package\n{}\nbspm.recipe\n{}", destination.string(), record, recipe);
        if (baseline) {
            std::println("Would set baseline: package {} {}#0", name, manifest.version);
        }
        return true;
    }

    // Move both files together before changing the pin. Roll back only this
    // release if the second rename fails, including any new empty parents.
    std::vector<fs::path> created;
    for (auto path = directory; !fs::exists(path); path = path.parent_path()) {
        created.push_back(path);
    }
    fs::create_directories(directory);
    if (package_file_type(destination) != fs::file_type::not_found) {
        std::println("Error: '{}' already exists. Publish a new version.", destination.string());
        return false;
    }
    fs::rename(entry, destination);
    if (baseline) {
        std::error_code ec;
        fs::rename(updated, baseline_path, ec);
        if (ec) {
            std::println("Error: cannot update baseline: {}", ec.message());
            fs::rename(destination, entry, ec);
            if (ec) {
                std::println("Error: failed to roll back '{}': {}", destination.string(), ec.message());
            } else {
                for (const auto& path : created) {
                    fs::remove(path, ec);
                }
            }
            return false;
        }
    }
    std::println("Published {} {}#0 in '{}'{}", name, manifest.version, registry.root.string(),
        baseline ? " and updated baseline" : "");
    return true;
}

auto validate_package_solution(RegistryIndex& registry, const PackageRequirement& root,
    const fs::path& temporary_root) -> bool {
    DependenciesConfig dependencies;
    dependencies.requirements.push_back(root);
    PackageSolution solution;
    ProjectConfig project;
    project.name = "package-validation";
    project.root = temporary_root;
    if (!resolve_package_graph(registry, dependencies, {}, PackageResolutionMode::UpdateAll, {}, solution)
        || !import_package_solution(project, solution)) {
        return false;
    }
    for (const auto& target : project.targets) {
        std::error_code ec;
        if (!fs::exists(target.path, ec)) {
            std::println("Error: package target '{}' uses missing source path '{}'", target.name,
                target.path.string());
            return false;
        }
    }

    const auto target_names = project_target_names(project);
    std::vector<const TargetConfig*> order;
    return collect_project_build_order(project, target_names, order);
}

auto package_validate_command(const fs::path& argument) -> bool {
    fs::path metadata_path;
    fs::path registry_root;
    if (!package_metadata_path_from_argument(argument, metadata_path)
        || !find_package_registry_root(metadata_path, registry_root)) {
        return false;
    }

    PackageMetadata metadata;
    if (!parse_package_metadata(metadata_path, metadata)
        || !validate_package_metadata_placement(registry_root, metadata_path, metadata)) {
        return false;
    }

    RegistryIndex registry;
    if (!load_registry_index(registry_root, registry)) {
        return false;
    }
    auto* candidates = registry_candidates_for(registry, metadata.name);
    const auto reference = metadata.version + "#" + std::to_string(metadata.package_revision);
    if (!candidates || std::none_of(candidates->begin(), candidates->end(), [&](const auto& candidate) {
            return package_reference(candidate) == reference;
        })) {
        std::println("Error: package '{} {}' is not indexed by its registry", metadata.name, reference);
        return false;
    }

    ValidationTemporaryRoot temporary;
    if (!create_validation_temporary_root(temporary)
        || !validate_package_solution(registry, { .name = metadata.name, .version = reference }, temporary.path)) {
        return false;
    }
    std::println("validated package '{} {}'", metadata.name, reference);
    return true;
}

auto discover_registry_package_versions(RegistryIndex& registry,
    std::vector<PackageRequirement>& versions, std::size_t& package_count) -> bool {
    const auto packages_root = registry.root / "packages";
    std::error_code ec;
    if (!fs::exists(packages_root, ec) || !fs::is_directory(packages_root, ec)) {
        std::println("Error: registry does not contain a packages directory '{}'", packages_root.string());
        return false;
    }

    std::unordered_set<std::string> package_names;
    for (fs::recursive_directory_iterator it {
             packages_root, fs::directory_options::skip_permission_denied, ec }, end;
        !ec && it != end; it.increment(ec)) {
        std::error_code entry_ec;
        if (!it->is_regular_file(entry_ec) || it->path().filename() != "bspm.package") {
            continue;
        }

        PackageMetadata metadata;
        const auto metadata_path = fs::absolute(it->path()).lexically_normal();
        if (!parse_package_metadata(metadata_path, metadata)
            || !validate_package_metadata_placement(registry.root, metadata_path, metadata)) {
            return false;
        }
        package_names.insert(metadata.name);
        versions.push_back({
            .name = metadata.name,
            .version = metadata.version + "#" + std::to_string(metadata.package_revision),
        });
    }
    if (ec) {
        std::println("Error: couldn't inspect registry packages '{}': {}", packages_root.string(), ec.message());
        return false;
    }
    if (versions.empty()) {
        std::println("Error: registry '{}' does not contain any package versions", registry.root.string());
        return false;
    }

    std::sort(versions.begin(), versions.end(), [](const auto& left, const auto& right) {
        return std::tie(left.name, left.version) < std::tie(right.name, right.version);
    });
    const auto duplicate = std::adjacent_find(versions.begin(), versions.end(), [](const auto& left, const auto& right) {
        return left.name == right.name && left.version == right.version;
    });
    if (duplicate != versions.end()) {
        std::println("Error: registry contains duplicate package version '{} {}'", duplicate->name,
            duplicate->version);
        return false;
    }
    package_count = package_names.size();
    return true;
}

auto validate_registry_baseline_references(RegistryIndex& registry) -> bool {
    for (const auto& [package, reference] : registry.baseline) {
        auto* candidates = registry_candidates_for(registry, package);
        if (!candidates) {
            return false;
        }
        VersionConstraint constraint;
        if (!parse_version_constraint(reference, constraint)) {
            std::println("Error: registry baseline for '{}' has invalid reference '{}'", package, reference);
            return false;
        }
        if (std::none_of(candidates->begin(), candidates->end(), [&](const auto& candidate) {
                return version_constraint_matches(
                    constraint, candidate.semantic_version, candidate.metadata.package_revision);
            })) {
            std::println("Error: registry baseline '{} {}' does not reference an available package version", package,
                reference);
            return false;
        }
    }
    return true;
}

auto registry_validate_command(const fs::path& argument) -> bool {
    RegistryIndex registry;
    if (!load_registry_index(argument, registry)) {
        return false;
    }

    std::vector<PackageRequirement> versions;
    std::size_t package_count = 0;
    if (!discover_registry_package_versions(registry, versions, package_count)
        || !validate_registry_baseline_references(registry)) {
        return false;
    }

    ValidationTemporaryRoot temporary;
    if (!create_validation_temporary_root(temporary)) {
        return false;
    }
    for (const auto& package : versions) {
        if (!validate_package_solution(registry, package, temporary.path)) {
            std::println("Error: validation failed for package '{} {}'", package.name, package.version);
            return false;
        }
    }

    std::println("validated registry '{}': {} packages, {} versions", registry.root.string(), package_count,
        versions.size());
    return true;
}

struct ValidationCommandConfiguration {
    fs::path path { fs::current_path() };
};

auto parse_validation_command_configuration(std::string_view command, int argc, char* argv[],
    ValidationCommandConfiguration& configuration) -> bool {
    if (argc < 3 || std::string_view { argv[2] } != ValidateTag) {
        std::println("Error: {} expects the '{}' subcommand", command, ValidateTag);
        return false;
    }
    if (argc > 4) {
        std::println("Error: {} {} accepts at most one path", command, ValidateTag);
        return false;
    }
    if (argc == 4) {
        const std::string_view path { argv[3] };
        if (path.starts_with('-')) {
            std::println("Error: invalid option '{}' for {} {}", path, command, ValidateTag);
            return false;
        }
        configuration.path = argv[3];
    }
    return true;
}

int main(int argc, char* argv[]) {

    Context context;

    if (argc < 2) {
        init_context(context, HelpTag, {});
        help_command(context, {});
        return 0;
    }

    std::string_view command { argv[1] };

    if (command == HelpTag) {
        init_context(context, HelpTag, {});
        help_command(context, argc > 2 ? std::string_view { argv[2] } : std::string_view {});
        return 0;
    }

    if (command == VersionTag) {
        init_context(context, VersionTag, {});
        version_command(context);
        return 0;
    }

    if (command == DoctorTag) {
        if (!init_doctor_context(context, argc, argv, 2)) {
            std::println("Type '{} help {}' for more description.", context.name, DoctorTag);
            return 1;
        }
        return doctor_command(context) ? 0 : 1;
    }

    if (command == PackageTag || command == RegistryTag) {
        ValidationCommandConfiguration configuration;
        if (!parse_validation_command_configuration(command, argc, argv, configuration)) {
            std::println("Type '{} help {}' for more description.", context.name, command);
            return 1;
        }
        if (command == PackageTag) {
            return package_validate_command(configuration.path) ? 0 : 1;
        }
        return registry_validate_command(configuration.path) ? 0 : 1;
    }

    if (command == PublishTag) {
        const std::vector<std::string_view> args(argv + 2, argv + argc);
        try {
            return publish_command(args) ? 0 : 1;
        } catch (const fs::filesystem_error& error) {
            std::println("Error: cannot publish package: {}", error.what());
            return 1;
        }
    }

    if (command == ResolveTag || command == LockTag) {
        std::vector<std::string_view> args(argv + 2, argv + argc);
        return resolution_command(command, args) ? 0 : 1;
    }

    if (command == InstallTag || command == UpdateTag || command == AddTag || command == RemoveTag
        || command == SearchTag || command == InfoTag || command == OutdatedTag) {
        DependencyCommandConfiguration configuration;
        if (!parse_dependency_command_configuration(command, argc, argv, configuration)) {
            std::println("Type '{} help {}' for more description.", context.name, command);
            return 1;
        }

        ProjectConfig dependency_project;
        if (!load_dependency_project(configuration.project_root, dependency_project)) {
            return 1;
        }

        if (command == SearchTag) {
            return search_packages_command(dependency_project, configuration.package) ? 0 : 1;
        }
        if (command == InfoTag) {
            return info_package_command(dependency_project, configuration.package) ? 0 : 1;
        }
        if (command == OutdatedTag) {
            return outdated_packages_command(std::move(dependency_project)) ? 0 : 1;
        }

        if (command == InstallTag) {
            Context profile;
            if (!apply_build_options(profile, configuration.packages.profile, InstallTag)
                || !prepare_project_packages(dependency_project, PackageResolutionMode::UseLock, {}, configuration.packages)) {
                return 1;
            }
            std::println("installed dependencies for '{}'", dependency_project.root.string());
            return 0;
        }

        if (command == AddTag) {
            if (!add_project_dependency(dependency_project, configuration.package, configuration.version)) {
                return 1;
            }
            if (configuration.version.empty()) {
                std::println("added '{}' to bspm.manifest", configuration.package);
            } else {
                std::println("added '{} {}' to bspm.manifest", configuration.package, configuration.version);
            }
            return 0;
        }

        if (command == RemoveTag) {
            if (!remove_project_dependency(dependency_project, configuration.package)) {
                return 1;
            }
            std::println("removed '{}' from bspm.manifest", configuration.package);
            return 0;
        }

        const auto mode = configuration.package.empty()
            ? PackageResolutionMode::UpdateAll
            : PackageResolutionMode::UpdatePackage;
        if (!prepare_project_packages(dependency_project, mode, configuration.package)) {
            return 1;
        }
        if (configuration.package.empty()) {
            std::println("updated all dependencies for '{}'", dependency_project.root.string());
        } else {
            std::println("updated '{}' and its dependency closure for '{}'", configuration.package,
                dependency_project.root.string());
        }
        return 0;
    }

    if (command == TestTag) {
        return test_command(argc, argv) ? 0 : 1;
    }

    ProjectConfig project;
    bool project_present = false;
    if (!load_project_config_if_present(project, project_present) && project_present) {
        return 1;
    }

    if (command == BuildTag) {
        fs::path dir;
        int32_t option_index = 2;
        if (argc > 2 && !is_option_argument(argv[2])) {
            dir = argv[2];
            option_index = 3;
        }

        std::vector<std::string_view> cli_options;
        for (int32_t idx = option_index; idx < argc; ++idx) {
            cli_options.push_back(argv[idx]);
        }

        const bool force_project = contains_option(cli_options, ProjectOptTag);
        if (force_project) {
            ProjectConfig explicit_project;
            bool explicit_project_present = false;
            const auto project_root = dir.empty() ? fs::current_path() : dir;
            if (!load_project_config_if_present(explicit_project, explicit_project_present, project_root)) {
                if (!explicit_project_present) {
                    std::println(
                        "Error: '{}' does not contain a non-empty bspm.build", fs::absolute(project_root).string());
                }
                return 1;
            }

            project = std::move(explicit_project);
            project_present = true;
        }

        const auto subject = dir.generic_string();
        const bool use_project = force_project
            || (project_present && (dir.empty() || subject == "all" || has_project_target(project, subject)));
        if (use_project) {
            std::vector<std::string_view> requested_targets;
            if (force_project) {
                if (!project.default_target.empty()) {
                    requested_targets.push_back(project.default_target);
                } else {
                    std::println("Error: project does not define a default target");
                    return 1;
                }
            } else if (subject == "all") {
                requested_targets = project_target_names(project);
            } else if (!dir.empty()) {
                requested_targets.push_back(subject);
            } else if (!project.default_target.empty()) {
                requested_targets.push_back(project.default_target);
            } else {
                std::println("Error: project does not define a default target");
                return 1;
            }

            return build_project(project, requested_targets, cli_options) ? 0 : 1;
        }

        const auto implicit_root = dir.empty() || subject == "all" ? fs::current_path() : dir;
        if (package_inputs_present(implicit_root) || contains_option(cli_options, LockedOptTag)
            || contains_option(cli_options, OfflineOptTag)) {
            ProjectConfig implicit_project;
            if (!create_implicit_project(implicit_root, implicit_project)) {
                return 1;
            }
            const std::array<std::string_view, 1> requested_targets { implicit_project.default_target };
            return build_project(implicit_project, requested_targets, cli_options) ? 0 : 1;
        }

        if (!init_context(context, BuildTag, { .argc = argc, .index = option_index, .argv = argv })) {
            std::println("Type '{} help {}' for more description.", context.name, BuildTag);
            return 1;
        }
        return build_command(context, dir) ? 0 : 1;
    }

    if (command == GraphTag) {
        fs::path dir;
        int32_t option_index = 2;
        if (argc > 2 && !is_option_argument(argv[2])) {
            dir = argv[2];
            option_index = 3;
        }

        std::vector<std::string_view> cli_options;
        for (int32_t idx = option_index; idx < argc; ++idx) {
            cli_options.push_back(argv[idx]);
        }

        const bool force_project = contains_option(cli_options, ProjectOptTag);
        if (force_project) {
            ProjectConfig explicit_project;
            bool explicit_project_present = false;
            const auto project_root = dir.empty() ? fs::current_path() : dir;
            if (!load_project_config_if_present(explicit_project, explicit_project_present, project_root)) {
                if (!explicit_project_present) {
                    std::println(
                        "Error: '{}' does not contain a non-empty bspm.build", fs::absolute(project_root).string());
                }
                return 1;
            }

            project = std::move(explicit_project);
            project_present = true;
        }

        const auto subject = dir.generic_string();
        const bool use_project = force_project
            || (project_present && (dir.empty() || subject == "all" || has_project_target(project, subject)));
        if (use_project) {
            std::vector<std::string_view> requested_targets;
            if (force_project) {
                if (!project.default_target.empty()) {
                    requested_targets.push_back(project.default_target);
                } else {
                    std::println("Error: project does not define a default target");
                    return 1;
                }
            } else if (subject == "all") {
                requested_targets = project_target_names(project);
            } else if (!dir.empty()) {
                requested_targets.push_back(subject);
            } else if (!project.default_target.empty()) {
                requested_targets.push_back(project.default_target);
            } else {
                std::println("Error: project does not define a default target");
                return 1;
            }

            return graph_project(project, requested_targets, cli_options) ? 0 : 1;
        }

        const auto implicit_root = dir.empty() || subject == "all" ? fs::current_path() : dir;
        if (package_inputs_present(implicit_root) || contains_option(cli_options, LockedOptTag)
            || contains_option(cli_options, OfflineOptTag)) {
            ProjectConfig implicit_project;
            if (!create_implicit_project(implicit_root, implicit_project)) {
                return 1;
            }
            const std::array<std::string_view, 1> requested_targets { implicit_project.default_target };
            return graph_project(implicit_project, requested_targets, cli_options) ? 0 : 1;
        }

        if (!init_context(context, GraphTag, { .argc = argc, .index = option_index, .argv = argv })) {
            std::println("Type '{} help {}' for more description.", context.name, GraphTag);
            return 1;
        }
        return graph_command(context, dir) ? 0 : 1;
    }

    if (command == CompileCommandsTag) {
        fs::path dir;
        int32_t option_index = 2;
        if (argc > 2 && !is_option_argument(argv[2])) {
            dir = argv[2];
            option_index = 3;
        }

        std::vector<std::string_view> cli_options;
        for (int32_t idx = option_index; idx < argc; ++idx) {
            cli_options.push_back(argv[idx]);
        }

        const bool force_project = contains_option(cli_options, ProjectOptTag);
        if (force_project) {
            ProjectConfig explicit_project;
            bool explicit_project_present = false;
            const auto project_root = dir.empty() ? fs::current_path() : dir;
            if (!load_project_config_if_present(explicit_project, explicit_project_present, project_root)) {
                if (!explicit_project_present) {
                    std::println(
                        "Error: '{}' does not contain a non-empty bspm.build", fs::absolute(project_root).string());
                }
                return 1;
            }

            project = std::move(explicit_project);
            project_present = true;
        }

        const auto subject = dir.generic_string();
        const bool use_project = force_project
            || (project_present && (dir.empty() || subject == "all" || has_project_target(project, subject)));
        if (use_project) {
            std::vector<std::string_view> requested_targets;
            if (force_project) {
                if (!project.default_target.empty()) {
                    requested_targets.push_back(project.default_target);
                } else {
                    std::println("Error: project does not define a default target");
                    return 1;
                }
            } else if (subject == "all") {
                requested_targets = project_target_names(project);
            } else if (!dir.empty()) {
                requested_targets.push_back(subject);
            } else if (!project.default_target.empty()) {
                requested_targets.push_back(project.default_target);
            } else {
                std::println("Error: project does not define a default target");
                return 1;
            }

            return compile_commands_project(project, requested_targets, cli_options) ? 0 : 1;
        }

        const auto implicit_root = dir.empty() || subject == "all" ? fs::current_path() : dir;
        if (package_inputs_present(implicit_root) || contains_option(cli_options, LockedOptTag)
            || contains_option(cli_options, OfflineOptTag)) {
            ProjectConfig implicit_project;
            if (!create_implicit_project(implicit_root, implicit_project)) {
                return 1;
            }
            const std::array<std::string_view, 1> requested_targets { implicit_project.default_target };
            return compile_commands_project(implicit_project, requested_targets, cli_options) ? 0 : 1;
        }

        if (!init_context(context, CompileCommandsTag, { .argc = argc, .index = option_index, .argv = argv })) {
            std::println("Type '{} help {}' for more description.", context.name, CompileCommandsTag);
            return 1;
        }
        return write_single_target_compile_commands(context, dir) ? 0 : 1;
    }

    if (command == RunTag) {
        fs::path dir;
        int32_t option_index = 2;
        if (argc > 2 && !is_option_argument(argv[2])) {
            dir = argv[2];
            option_index = 3;
        }

        if (!init_context(context, RunTag, { .argc = argc, .index = option_index, .argv = argv })) {
            std::println("Type '{} help {}' for more description.", context.name, RunTag);
            return 1;
        }

        const auto subject = dir.generic_string();
        const bool use_project = project_present && (dir.empty() || has_project_target(project, subject));
        if (use_project) {
            std::string_view target_name;
            if (!dir.empty()) {
                target_name = subject;
            } else if (!project.default_target.empty()) {
                target_name = project.default_target;
            } else {
                std::println("Error: project does not define a default target");
                return 1;
            }

            return run_project_target(project, target_name, context.verbose) ? 0 : 1;
        }

        return run_command(context, dir) ? 0 : 1;
    }

    if (command == CleanTag) {
        fs::path dir;
        int32_t option_index = 2;
        if (argc > 2 && !is_option_argument(argv[2])) {
            dir = argv[2];
            option_index = 3;
        }

        if (!init_context(context, CleanTag, { .argc = argc, .index = option_index, .argv = argv })) {
            std::println("Type '{} help {}' for more description.", context.name, CleanTag);
            return 1;
        }

        const auto subject = dir.generic_string();
        const bool use_project
            = project_present && (dir.empty() || subject == "all" || has_project_target(project, subject));
        if (use_project) {
            std::vector<std::string_view> target_names;
            if (subject == "all") {
                target_names = project_target_names(project);
            } else if (!dir.empty()) {
                target_names.push_back(subject);
            } else if (!project.default_target.empty()) {
                target_names.push_back(project.default_target);
            } else {
                std::println("Error: project does not define a default target");
                return 1;
            }

            return clean_project_targets(project, target_names, context.verbose) ? 0 : 1;
        }

        return clean_command(context, dir) ? 0 : 1;
    }

    if (command == InitTag) {
        fs::path dir { "." };
        int32_t option_index = 2;
        if (argc > 2 && !is_option_argument(argv[2])) {
            dir = argv[2];
            option_index = 3;
        }

        if (!init_context(context, InitTag, { .argc = argc, .index = option_index, .argv = argv })) {
            std::println("Type '{} help {}' for more description.", context.name, InitTag);
            return 1;
        }
        DependenciesConfig dependencies;
        LockConfig lock;
        if (!load_package_inputs(dir, dependencies, lock)) {
            return 1;
        }
        return init_command(context, dir) ? 0 : 1;
    }

    std::println("Error: '{}' unknown command!", command);
    std::println("Type '{} help' for command list.", context.name);

    return 1;
}
