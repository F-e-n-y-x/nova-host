/**
 * @file tests/tests_child_process.h
 * @brief Helper programs (Xvfb, dbus-daemon) for Linux tests.
 */
#pragma once

// standard includes
#include <csignal>
#include <string>
#include <vector>

// platform includes
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

namespace child_process {
  struct child_t {
    pid_t pid = -1;
    std::string line;  ///< First line the program printed: its display number or bus address.
  };

  /**
   * @brief Start a program that reports readiness by printing one line to a descriptor.
   * @param args Program and arguments; "@FD@" becomes the descriptor number.
   * @return The process and its line, empty when it could not start.
   */
  inline child_t start(std::vector<std::string> args) {
    int fds[2];
    if (pipe(fds) != 0) {
      return {};
    }
    const std::string fd = std::to_string(fds[1]);
    std::vector<char *> argv;
    for (auto &arg : args) {
      if (const auto at = arg.find("@FD@"); at != std::string::npos) {
        arg.replace(at, 4, fd);
      }
      argv.push_back(arg.data());
    }
    argv.push_back(nullptr);
    child_t child;
    child.pid = fork();
    if (child.pid == 0) {
      // Die with the watcher: a helper left behind keeps gtest's result pipe open and hangs the test.
      prctl(PR_SET_PDEATHSIG, SIGKILL);
      close(fds[0]);
      execvp(argv[0], argv.data());
      _exit(127);
    }
    close(fds[1]);
    for (char c; read(fds[0], &c, 1) == 1 && c != '\n';) {
      child.line += c;
    }
    close(fds[0]);
    return child;
  }

  inline void stop(const child_t &child) {
    if (child.pid > 0) {
      kill(child.pid, SIGTERM);
      waitpid(child.pid, nullptr, 0);
    }
  }
}  // namespace child_process
