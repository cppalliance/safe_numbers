// Run a callable in a fork()ed child and report how the child ended (C.POLICY.STRICT.1).
//
//   auto r {sn::run_in_child([] { auto x {strict_u8 {255} + strict_u8 {1}}; (void)x; })};
//   r.how == sn::child_end::exited && r.code == EXIT_FAILURE
//
// child_end: returned (f returned normally), threw (f let an exception escape), exited
// (std::exit or _exit with r.code), signaled (r.sig; abort() gives SIGABRT).
// r.out is everything the child wrote to stdout and stderr. Under gcc-noexcept a library
// throw prints "EXCEPTION: <what>" and aborts: r.how == signaled and r.exception_type()
// names the type. Rules: call it only from a single-threaded process (never from sweep
// worker threads); stdio is flushed before fork.

#ifndef SN_HARNESS_EXIT_PROBE_HPP
#define SN_HARNESS_EXIT_PROBE_HPP

#include <csignal>
#include <cxxabi.h>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <typeinfo>
#include <unistd.h>

namespace sn
{

enum class child_end
{
    returned,
    threw,
    exited,
    signaled,
    fork_failed
};

inline constexpr int child_returned_code {117};
inline constexpr int child_threw_code {118};

struct child_result
{
    child_end how {child_end::fork_failed};
    int code {0};
    int sig {0};
    std::string out {};

    // The exception type the child reported ("EXCEPTION-TYPE:" or "SN-THREW-TYPE:" line), or "".
    std::string exception_type() const
    {
        for (const char* tag : {"EXCEPTION-TYPE: ", "SN-THREW-TYPE: "})
        {
            const auto p {out.find(tag)};
            if (p != std::string::npos)
            {
                const auto b {p + std::string {tag}.size()};
                return out.substr(b, out.find('\n', b) - b);
            }
        }
        return "";
    }

    std::string describe() const
    {
        switch (how)
        {
            case child_end::returned:
                return "returned";
            case child_end::threw:
                return "threw " + exception_type();
            case child_end::exited:
                return "exit(" + std::to_string(code) + ")";
            case child_end::signaled:
                return "signal " + std::to_string(sig) +
                       (exception_type().empty() ? "" : " after EXCEPTION " + exception_type());
            case child_end::fork_failed:
                return "fork failed";
        }
        return "?";
    }
};

template <class F>
child_result run_in_child(F&& f)
{
    child_result r {};
    std::fflush(nullptr);
    int fds[2];
    if (pipe(fds) != 0)
    {
        return r;
    }
    const pid_t pid {fork()};
    if (pid < 0)
    {
        close(fds[0]);
        close(fds[1]);
        return r;
    }
    if (pid == 0)
    {
        close(fds[0]);
        dup2(fds[1], 1);
        dup2(fds[1], 2);
        close(fds[1]);
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
        try
        {
            f();
        }
        catch (const std::exception& e)
        {
            int st {0};
            char* dm {abi::__cxa_demangle(typeid(e).name(), nullptr, nullptr, &st)};
            std::printf("SN-THREW-TYPE: %s\nSN-THREW-WHAT: %s\n", dm != nullptr ? dm : typeid(e).name(), e.what());
            std::fflush(nullptr);
            _exit(child_threw_code);
        }
        catch (...)
        {
            std::printf("SN-THREW-TYPE: unknown\n");
            std::fflush(nullptr);
            _exit(child_threw_code);
        }
#else
        f();
#endif
        std::fflush(nullptr);
        _exit(child_returned_code);
    }
    close(fds[1]);
    char buf[4096];
    ssize_t n {};
    while ((n = read(fds[0], buf, sizeof(buf))) > 0)
    {
        r.out.append(buf, static_cast<std::size_t>(n));
    }
    close(fds[0]);
    int status {0};
    while (waitpid(pid, &status, 0) < 0)
    {
    }
    if (WIFEXITED(status))
    {
        r.code = WEXITSTATUS(status);
        r.how = r.code == child_returned_code ? child_end::returned
                : r.code == child_threw_code  ? child_end::threw
                                              : child_end::exited;
    }
    else if (WIFSIGNALED(status))
    {
        r.how = child_end::signaled;
        r.sig = WTERMSIG(status);
    }
    return r;
}

} // namespace sn

#endif // SN_HARNESS_EXIT_PROBE_HPP
