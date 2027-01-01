#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

namespace {
volatile std::sig_atomic_t stop_requested = 0;

void handle_stop(int) noexcept
{
    stop_requested = 1;
}
} // namespace

int main(int argc, char** argv)
{
    std::signal(SIGTERM, handle_stop);
    std::signal(SIGINT, handle_stop);

    if (const char* log_path = std::getenv("POTREBY_FAKE_FFPLAY_LOG")) {
        std::ofstream log(log_path, std::ios::app);
        if (!log) {
            return 90;
        }
        log << "BEGIN\n";
        for (int index = 1; index < argc; ++index) {
            log << argv[index] << '\n';
        }
        log.flush();
        if (!log) {
            return 91;
        }
    }

    while (stop_requested == 0) {
        std::pause();
    }
    return 0;
}
