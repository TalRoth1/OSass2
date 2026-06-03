#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define TEAMS 3
#define RUNNERS_PER_TEAM 5
#define TARGET_SCORE 30
#define SCORE_FILE "race_scores.dat"

int update_shared_score(int team_id) {
    int scores[TEAMS] = {0};
    int any_team_won = 0;
    
    int fd = open(SCORE_FILE, 0); 
    if (fd >= 0) {
        read(fd, scores, sizeof(scores));
        close(fd);
    }

    for (int i = 0; i < TEAMS; i++) {
        if (scores[i] >= TARGET_SCORE) {
            any_team_won = 1;
            break;
        }
    }

    if (any_team_won) {
        return -1; 
    }

    scores[team_id]++;
    int current_score = scores[team_id];

    fd = open(SCORE_FILE, 0x002 | 0x200); 
    if (fd >= 0) {
        write(fd, scores, sizeof(scores));
        close(fd);
    }

    return current_score;
}

void run_runner(int lock_id, int team_id) {
    setgid(team_id);

    while (1) {
        israeli_acquire(lock_id);

        int updated_score = update_shared_score(team_id);
        
        if (updated_score == -1) {
            israeli_release(lock_id);
            exit(0);
        }
        
        printf("Runner %d (Team %d) acquired the baton\n", getpid(), team_id);
        printf("Team %d score = %d\n", team_id, updated_score);

        israeli_release(lock_id);

        if (updated_score >= TARGET_SCORE) {
            exit(0);
        }

        sleep(2); 
    }
}

int main(int argc, char *argv[]) {
    int c = 0; 

    if (argc > 1) {
        c = atoi(argv[1]);
    }

    printf("Starting Relay Race with c = %d...\n", c);

    int scores[TEAMS] = {0};
    int fd = open(SCORE_FILE, 0x002 | 0x200);
    if (fd >= 0) {
        write(fd, scores, sizeof(scores));
        close(fd);
    }

    int lock_id = israeli_create(c);
    if (lock_id < 0) {
        printf("Failed to create Israeli lock\n");
        exit(1);
    }

    for (int t = 0; t < TEAMS; t++) {
        for (int r = 0; r < RUNNERS_PER_TEAM; r++) {
            int pid = fork();
            if (pid < 0) {
                printf("Fork failed\n");
                exit(1);
            }
            if (pid == 0) {
                run_runner(lock_id, t);
            }
        }
    }

    for (int i = 0; i < (TEAMS * RUNNERS_PER_TEAM); i++) {
        wait(0);
    }

    israeli_destroy(lock_id);
    unlink(SCORE_FILE); 

    printf("Race completed cleanly.\n");
    exit(0);
}