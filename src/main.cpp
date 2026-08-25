#include "config.h"
#include "storage.h"
#include "job_manager.h"
#include "worker.h"
#include "scheduler.h"
#include "plugin_manager.h"
#include "monitor.h"
#include "logger.h"

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

static void printUsage() {
    std::cout << R"(QueueCTL (C++ Edition with MySQL)
Usage: queuectl <command> [options]

Commands:
  init                                            Initialize MySQL database and tables
  add "<command>" [--priority HIGH|MEDIUM|LOW]    Add a shell command job to the queue
  add-plugin <plugin_name> [--priority P]         Queue a plugin execution
  plugin <plugin_name>                            Run a plugin directly
  schedule "<cmd>" [--at "YYYY-MM-DD HH:MM:SS"] [--every <sec>] [--priority P] Schedule a job
  schedule-plugin <name> [--at ...] [--every ...] [--priority P]              Schedule a plugin
  scheduled                                       List scheduled jobs
  worker                                          Start worker thread pool
  scheduler                                       Start queue scheduler daemon
  dashboard                                       View queue statistics dashboard
  jobs                                            List recent jobs
  inspect <job_id>                                Inspect specific job details and output
)" << std::endl;
}

int main(int argc, char* argv[]) {
    Config::loadFromEnv();

    if (argc < 2) {
        printUsage();
        return 1;
    }

    std::string command = argv[1];

    try {
        if (command == "init") {
            Storage::initDb();
            std::cout << "Database initialized successfully." << std::endl;
        }
        else if (command == "add") {
            if (argc < 3) {
                std::cout << "Error: Specify command string. Example: queuectl add \"echo Hello\"" << std::endl;
                return 1;
            }
            std::string job_cmd = argv[2];
            Priority priority = Priority::MEDIUM;

            for (int i = 3; i < argc; ++i) {
                std::string arg = argv[i];
                if (arg == "--priority" && i + 1 < argc) {
                    priority = stringToPriority(argv[++i]);
                }
            }

            JobManager::enqueueJob(job_cmd, priority);
            std::cout << "Job added successfully." << std::endl;
        }
        else if (command == "add-plugin") {
            if (argc < 3) {
                std::cout << "Error: Specify plugin name." << std::endl;
                return 1;
            }
            std::string plugin_name = argv[2];
            Priority priority = Priority::MEDIUM;

            for (int i = 3; i < argc; ++i) {
                std::string arg = argv[i];
                if (arg == "--priority" && i + 1 < argc) {
                    priority = stringToPriority(argv[++i]);
                }
            }

            JobManager::enqueuePluginJob(plugin_name, priority);
            std::cout << "Plugin job added successfully." << std::endl;
        }
        else if (command == "plugin") {
            if (argc < 3) {
                std::cout << "Error: Specify plugin name." << std::endl;
                return 1;
            }
            std::string plugin_name = argv[2];
            auto [out, err] = PluginManager::runPlugin(plugin_name);
            if (!out.empty()) std::cout << out;
            if (!err.empty()) std::cerr << err;
        }
        else if (command == "schedule") {
            if (argc < 3) {
                std::cout << "Error: Specify command to schedule." << std::endl;
                return 1;
            }
            std::string sched_cmd = argv[2];
            std::string run_at = "";
            int interval_sec = 0;
            Priority priority = Priority::MEDIUM;

            for (int i = 3; i < argc; ++i) {
                std::string arg = argv[i];
                if (arg == "--at" && i + 1 < argc) {
                    run_at = argv[++i];
                } else if (arg == "--every" && i + 1 < argc) {
                    interval_sec = std::atoi(argv[++i]);
                } else if (arg == "--priority" && i + 1 < argc) {
                    priority = stringToPriority(argv[++i]);
                }
            }

            int id = Scheduler::scheduleJob(sched_cmd, priority, run_at, interval_sec);
            std::cout << "Scheduled job " << id << " created." << std::endl;
        }
        else if (command == "schedule-plugin") {
            if (argc < 3) {
                std::cout << "Error: Specify plugin name to schedule." << std::endl;
                return 1;
            }
            std::string plugin_name = argv[2];
            std::string run_at = "";
            int interval_sec = 0;
            Priority priority = Priority::MEDIUM;

            for (int i = 3; i < argc; ++i) {
                std::string arg = argv[i];
                if (arg == "--at" && i + 1 < argc) {
                    run_at = argv[++i];
                } else if (arg == "--every" && i + 1 < argc) {
                    interval_sec = std::atoi(argv[++i]);
                } else if (arg == "--priority" && i + 1 < argc) {
                    priority = stringToPriority(argv[++i]);
                }
            }

            int id = Scheduler::schedulePlugin(plugin_name, priority, run_at, interval_sec);
            std::cout << "Scheduled plugin job " << id << " created." << std::endl;
        }
        else if (command == "scheduled") {
            auto list = Scheduler::listScheduledJobs();
            Monitor::displayScheduledJobs(list);
        }
        else if (command == "worker") {
            std::cout << "Starting " << Config::WORKER_COUNT << " worker threads..." << std::endl;
            Worker::startWorkers(Config::WORKER_COUNT);
        }
        else if (command == "scheduler") {
            std::cout << "Starting scheduler daemon..." << std::endl;
            Scheduler::schedulerLoop();
        }
        else if (command == "dashboard") {
            Monitor::showDashboard();
        }
        else if (command == "jobs") {
            auto list = JobManager::listJobs();
            Monitor::displayJobs(list);
        }
        else if (command == "inspect") {
            if (argc < 3) {
                std::cout << "Error: Specify job ID." << std::endl;
                return 1;
            }
            int job_id = std::atoi(argv[2]);
            auto job_opt = JobManager::getJobById(job_id);
            if (!job_opt.has_value()) {
                std::cout << "Job not found." << std::endl;
                return 1;
            }
            Monitor::displayJob(job_opt.value());
        }
        else {
            std::cout << "Unknown command: " << command << "\n" << std::endl;
            printUsage();
            return 1;
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
