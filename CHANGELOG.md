# EZScoring engine change history

Newest first. The engine version is 2.4-rNN; r2 to r8 are the first reconstruction.

```
r62: no engine change.  A decathlon template and example (10 events, scores entered as World
     Athletics points) join the bundled templates and examples.  New test: example-decathlon.
r61: a meet can use all ten events (MAXEVENTS).  The event-name arrays held ten slots but
     defining event 10 also wrote "AA" into slot 10, past the end, which corrupted the
     event count: scores on a c line were read as summed pairs.  e_names, e_names_len
     and low now have MAXEVENTS + 1 slots.  New test: ten-events.
r60: a saved meet reloads without "Score 37.250 is outside 0 to the high score limit"
     warnings: the all around total that follows each competitor's scores in a file
     is ignored again (r58's range check had rejected it and stopped to ask).  A new
     meet (purge, template, example) resets the rotation count, so 'info' no longer
     estimates competitors per event from the previous meet's number of events.
r59: no change in behavior.  The 101 variables the modules shared (ezscoring.ext and
     the other modules' externs) and current_template are fields of one struct, ez
     (meet_state in ezscoring.h); ezscoring.ext is gone.  ezscoring.c is split into
     parse.c, scoring.c, reports.c, meetfile.c and templates.c; srtprnt.c into
     members.c, printer.c, sorting.c, labels.c and meettext.c.  The unused 'optional'
     setting is removed; leaf() is ez_leaf() (leaf is taken in the iOS SDK).
r58: a requested competitor number that is already used in the division is no longer
     given to a second competitor: the lowest free number is used and a NOTE says so.
     A score on a c line or in a file must be 0 up to the high score limit, like a typed
     score; an out-of-range value is not entered (earlier scores on the line are kept).
r57: EXAmples prints the  < path  line again; the closing 'example template' line is gone.
r56: EXAmples no longer prints the  < path  line (-install does it).
r55: the other EXAmples lines (load path, closing line) start with '# ' too.
r54: printed #! notes start with '# ' so they read as comments.
r53: EXAmples <name> -install loads the example as a new meet.
r52: EXAmples <name> prints the exact  < path  that loads the example.
r51: EXAmples <name> also shows the example's #! notes.
r50: the dressage example tells, in #! notes, how to see its scores.
r49: bundled dressage example (16 riders, three judges' percentages).
r48: a #! line in a file is shown after the file loads (template notes); the
     d and t listings no longer print on a load (the NOTE lines say it).
r47: bundled dressage template (USEF tests, one event per judge).
r46: Mac App Store build: runs in the App Sandbox (its own data folder,
     bundled templates and examples, TMPDIR for work files).
r45: CREDits also prints the background of the program.
r44: d and t (and DIVision and TEAM, now the same commands) list with
     counts, show members in the member report, and take an event
     number, -all and -statistics after the number; a title must be
     in quotes to define or rename.
r43: a line with an unclosed quote no longer runs past the end of the
     line buffer (it crashed the program).
r42: HELPMode [short|long] toggles one-sentence help (remembered).
r41: ZEROscores [d|t|comp#...] sets scores to zero after asking.
r40: bare '<' shows a meet in the meet folder by name on the iPad too.
r39: renamed EZScoring everywhere (program, files, bundle, data folder
     ~/.EZScoring, moved from ~/.EZScore on first run).
r38: file messages show the leaf name only; iPad: .lastmeet lives in
     the Meets folder.
r37: a bare "<" no longer reads; it offers "< <meet>" on the entry
     line (Did you mean ...) for Return to confirm.
r36: the last meet read or saved is remembered in .lastmeet; a bare
     "<" reloads it.
r35: coach list note shortened to "Places per comp divisions (div):".
r34: the coach list (team -all) sizes its columns by the data
     shown, so it is about 20 characters narrower.
r33: the rotation heading no longer repeats the typed keyword.
r32: the random rotation shuffle skips a swap with itself as well.
r31: rotation shuffle no longer copies the middle entry onto itself
     (odd counts aborted the iPad build).
r30: trailing blanks on an interactive line are ignored.
r29: score entry accepts a bracketed group of judges' scores,
     '<comp#> [ 8.5 8.7 ]', entered as their average.
r28: a second EZScoring started in the same directory is warned
     that the data file is in use (flock on .ezscoring.lock).
r27: ABout c|t|d <#> displays everything about one competitor,
     team, or division: identity, members, scores, visibility.
r25: CATfile <file> shows a stored file's contents and DELfile
     <file> removes one (after asking); both use the LISt names
     (minimum syntax CAT and DEL; renamed in r26).
r24: optional scoring retired (gymnastics no longer separates
     compulsory and optional): the optional and elitefactor
     commands are gone, files save one score per event (legacy
     pair files load with each pair summed), and -3/-4 final
     reports collapse to the two line style.  New LISt command
     shows the files stored in ~/.EZScoring.
r23: the score column floor follows the highscore setting (and
     the all around column allows for the sum over every event),
     so high scoring competitions keep aligned columns.
r22: short event names (V, AA) floor at the data width: 6 for a
     score cell (xx.xxx), 12 when the place shares the cell.
r21: report columns are sized by the event name (plus two spaces)
     rather than fixed widths (colw in srtprnt.c); any event
     based competition gets natural column spacing.
r20: SAVe and REAd commands; they and > and < resolve names in
     ~/.EZScoring with a default .ez extension (SAVe with no name
     prompts).  The print spooler name is now 'printer' and jobs
     are formatted for 8.5 x 11 portrait pages.
r17: no 'EZScoring> ' prompt when input is piped; the GUI window
     provides its own command field.
r16: credits modernized: copyright now 1993, 2026; shareware
     registration text and mailing address removed.
r15: score entry help topic moved from the single character
     group to scores and standings, listed as SCORE.
r14: help loads quietly (no file banner); 'help credits' details
     the credits, and the menu CREDits item runs the command.
r13: standard menu bar in the GUI; the Help menu is built from
     ezscoring.hlp and topics print their instruction details.
r12: native GUI app (app/EZScoringGUI.m) replaces the Terminal
     launcher; stdout is line buffered when piped so the window
     sees output immediately.
r11: EZScoring.app bundle (make install): Terminal launcher, help
     file found beside the executable, data in ~/Documents/EZScoring.
r10: screen paging is off by default (screensize 999); terminals
     scroll now.  'screen 24' restores the 1993 pause behavior.
r9: fixed a 1993 crash on single word competitor names (strrchr
    NULL dereference in editcmd.c and keyword.c).
r8: the word forms EVent/EVents are accepted for the 'e' command
    ('event 1 ...' previously failed parsing 'vent' as number 0).
r7: help topics grouped by function ('=' section headers in the
    help file; print_help_topics in sendhelp.c renders them).
r6: gettoken expands a leading ~/ in tokens to $HOME so shell
    style file names work in every file taking command.
r5: printer name 'lpr' pipes print output to the system printer
    (open_printer in srtprnt.c), restoring 1993 paper printing.
r4: interactive prompt now uses libedit so backspace, arrow keys
    and command history work at the terminal.
r3: restored the STATistics command (stat_help in ezscoring.h showed
    the lost ezscoring.c had one; it was missed in r1).
r2: fixed stcompare() in ezstat.c (compared pointers, not values).
```
