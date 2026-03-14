#include "ui/dashboard.h"
#include <csignal>
#include <cstdlib>
#include <unistd.h>
#include <getopt.h>
#include <ncursesw/ncurses.h>

volatile sig_atomic_t running = 1;

void signal_handler(int sig) {
    (void)sig;
    running = 0;
}

void daemonize() {
    if (fork() != 0) exit(0);
    setsid();
    if (fork() != 0) exit(0);
    chdir("/");
    freopen("/dev/null", "r", stdin);
    freopen("/dev/null", "w", stdout);
    freopen("/dev/null", "w", stderr);
}

int main(int argc, char* argv[]) {
    bool daemon_mode = false;
    double refresh_rate = 1.0;
    
    int opt;
    while ((opt = getopt(argc, argv, "dh:r:")) != -1) {
        switch (opt) {
            case 'd':
                daemon_mode = true;
                break;
            case 'r':
                refresh_rate = atof(optarg);
                break;
            case 'h':
            default:
                printf("Usage: %s [-d] [-r seconds]\n", argv[0]);
                printf("  -d  Daemon mode\n");
                printf("  -r  Refresh rate (default: 1.0)\n");
                return opt == 'h' ? 0 : 1;
        }
    }
    
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGHUP, signal_handler);
    
    if (daemon_mode) {
        daemonize();
    }
    
    Dashboard dashboard;
    dashboard.setRefreshRate(refresh_rate);
    
    int ms_timeout = static_cast<int>(refresh_rate * 1000);
    
    while (running) {
        dashboard.render();
        
        int ch = getch();
        if (ch == 'q' || ch == 'Q') {
            break;
        }
        
        usleep(ms_timeout * 1000);
    }
    
    return 0;
}
