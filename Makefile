# EZScoring (iPad repo) -- command line build of the scoring engine, for checking it on a Mac.
# The iPad app itself is built by Xcode (project.yml).  The engine source comes from the Mac
# repo: ./sync-engine.sh copies it here.
CC     = clang
CFLAGS = -O2 -Wall -Wno-comment
LDLIBS = -ledit -lsqlite3

# every .c file in src/ is part of the engine: a new file needs no list entry
SRCS = $(wildcard src/*.c)

ezscoring: $(SRCS) src/*.h src/ezscoring.ext
	$(CC) $(CFLAGS) -o ezscoring $(SRCS) $(LDLIBS)

clean:
	rm -f ezscoring
