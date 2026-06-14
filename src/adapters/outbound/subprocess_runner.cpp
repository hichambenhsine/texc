#include "texc/adapters/outbound/subprocess_runner.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#if defined(_WIN32)
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#else
  #include <sys/types.h>
  #include <sys/wait.h>
  #include <unistd.h>
#endif

namespace texc::adapters {

#if defined(_WIN32)
static std::string quote_arg_windows(const std::string& arg) {
    if (arg.empty()) return "\"\"";
    bool needs = false;
    for (char c : arg) {
        if (c == ' ' || c == '\t' || c == '"') { needs = true; break; }
    }
    if (!needs) return arg;
    std::string out = "\"";
    for (char c : arg) {
        if (c == '"') out += "\\\"";
        else out.push_back(c);
    }
    out += "\"";
    return out;
}
#endif

texc::ports::ProcessResult SubprocessRunner::run(const texc::ports::ProcessSpec& spec) {
    texc::ports::ProcessResult result;
    if (spec.program.empty()) {
        result.exit_code = 127;
        result.output = "empty program";
        return result;
    }

#if defined(_WIN32)
    std::string cmd = quote_arg_windows(spec.program);
    for (const auto& a : spec.args) {
        cmd += " ";
        cmd += quote_arg_windows(a);
    }

    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = NULL;

    HANDLE readPipe = NULL;
    HANDLE writePipe = NULL;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 0)) {
        result.exit_code = 1;
        result.output = "CreatePipe failed";
        return result;
    }
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.hStdError = writePipe;
    si.hStdOutput = writePipe;
    si.dwFlags |= STARTF_USESTDHANDLES;
    ZeroMemory(&pi, sizeof(pi));

    std::vector<char> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back('\0');
    const char* cwd = spec.working_directory.empty() ? NULL : spec.working_directory.c_str();

    BOOL ok = CreateProcessA(NULL, cmdBuf.data(), NULL, NULL, TRUE, 0, NULL, cwd, &si, &pi);
    CloseHandle(writePipe);
    if (!ok) {
        CloseHandle(readPipe);
        result.exit_code = 127;
        result.output = "CreateProcess failed for: " + spec.program;
        return result;
    }

    std::array<char, 4096> buffer{};
    DWORD bytesRead = 0;
    while (ReadFile(readPipe, buffer.data(), static_cast<DWORD>(buffer.size() - 1), &bytesRead, NULL) && bytesRead > 0) {
        result.output.append(buffer.data(), buffer.data() + bytesRead);
    }
    CloseHandle(readPipe);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    result.exit_code = static_cast<int>(exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return result;
#else
    int pipefd[2];
    if (pipe(pipefd) != 0) {
        result.exit_code = 1;
        result.output = "pipe() failed";
        return result;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        result.exit_code = 1;
        result.output = "fork() failed";
        return result;
    }

    if (pid == 0) {
        if (!spec.working_directory.empty()) {
            if (chdir(spec.working_directory.c_str()) != 0) {
                const char* msg = "chdir failed\n";
                ssize_t ignored = write(STDERR_FILENO, msg, 13);
                (void)ignored;
                _exit(127);
            }
        }
        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);

        std::vector<char*> argv;
        argv.reserve(spec.args.size() + 2);
        argv.push_back(const_cast<char*>(spec.program.c_str()));
        for (const auto& a : spec.args) argv.push_back(const_cast<char*>(a.c_str()));
        argv.push_back(nullptr);
        execvp(spec.program.c_str(), argv.data());
        const char* msg = "execvp failed\n";
        ssize_t ignored = write(STDERR_FILENO, msg, 14);
        (void)ignored;
        _exit(127);
    }

    close(pipefd[1]);
    std::array<char, 4096> buffer{};
    ssize_t n = 0;
    while ((n = ::read(pipefd[0], buffer.data(), buffer.size())) > 0) {
        result.output.append(buffer.data(), static_cast<size_t>(n));
    }
    close(pipefd[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) result.exit_code = WEXITSTATUS(status);
    else if (WIFSIGNALED(status)) result.exit_code = 128 + WTERMSIG(status);
    else result.exit_code = 1;
    return result;
#endif
}

} // namespace texc::adapters
