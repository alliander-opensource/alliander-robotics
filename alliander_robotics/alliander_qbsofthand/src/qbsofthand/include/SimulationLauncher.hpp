// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#ifndef SIMULATION_LAUNCHER_HPP_
#define SIMULATION_LAUNCHER_HPP_

#include <signal.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdlib>

/**
 * @brief Manages the lifecycle of the qbhand ROS 2 simulation process.
 *
 * The launcher terminates stale simulation processes, starts
 * `qbhand_simulation.launch.py` in a child process, and stops that process
 * group using graceful and forced shutdown where needed.
 */
class SimulationLauncher {
 public:
  /**
   * @brief Stop stale simulation processes and start a new ROS 2 launch
   * process.
   * @return bool True if the child process was created successfully; false if
   * fork() fails.
   */
  bool start() {
    kill_existing();
    pid_ = fork();
    if (pid_ < 0) {
      return false;
    }
    if (pid_ == 0) {
      setpgid(0, 0);
      prctl(PR_SET_PDEATHSIG, SIGINT);
      execlp("ros2", "ros2", "launch", "qbhand_simulation",
             "qbhand_simulation.launch.py", static_cast<char*>(nullptr));
      _exit(127);
    }
    setpgid(pid_, pid_);
    return true;
  }

  /**
   * @brief Stop the managed simulation process and wait for it to exit.
   *
   * Sends SIGINT to the process group, waits briefly for the child to exit,
   * and escalates to SIGKILL if it remains running.
   */
  void stop() {
    if (pid_ <= 0) {
      return;
    }
    kill(-pid_, SIGINT);
    for (int i = 0; i < 50; ++i) {
      if (waitpid(pid_, nullptr, WNOHANG) == pid_) {
        pid_ = -1;
        return;
      }
      usleep(100000);
    }
    kill(-pid_, SIGKILL);
    waitpid(pid_, nullptr, 0);
    pid_ = -1;
  }

  /**
   * @brief Terminate existing qbhand ROS 2 launch and simulator processes.
   *
   * Signals matching launch, joint-state simulator, and robot-state publisher
   * processes so stale instances do not remain alongside a newly started
   * simulation.
   */
  static void kill_existing() {
    std::system("pkill -INT -f 'ros2 launch qbhand_simulation'");
    for (int i = 0; i < 50; ++i) {
      if (std::system("pgrep -f 'ros2 launch qbhand_simulation' > /dev/null") !=
          0) {
        break;
      }
      usleep(100000);
    }

    std::system("pkill -f 'qbhand_joint_state_simulator'");
    std::system("pkill -f 'robot_state_publisher.*qbhand'");
  }

  /**
   * @brief Stop the managed simulation process before object destruction.
   */
  ~SimulationLauncher() { stop(); }

 private:
  /** @brief Process ID of the managed ROS 2 simulation child. */
  pid_t pid_{-1};
};

#endif  // SIMULATION_LAUNCHER_HPP_
