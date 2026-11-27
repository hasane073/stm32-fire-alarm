# PC uzerinde (gcc) birim testleri ve senaryo simulasyonu
CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Werror -O0 -g -I../Core/Inc -DSIMULATE_SENSORS=1
LOGIC   = ../Core/Src/alarm_logic.c ../Core/Src/sensor_conv.c \
          ../Core/Src/status_format.c ../Core/Src/sim_scenario.c

all: test_alarm_logic host_sim

test_alarm_logic: test_alarm_logic.c $(LOGIC)
	$(CC) $(CFLAGS) $^ -o $@
host_sim: host_sim.c $(LOGIC)
	$(CC) $(CFLAGS) $^ -o $@

run: all
	./test_alarm_logic
	./host_sim

clean:
	rm -f test_alarm_logic host_sim

.PHONY: all run clean
