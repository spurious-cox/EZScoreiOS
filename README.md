# EZScoring: Meet Competitions (iPad)

An iPad port of EZScoring. Copyright (c) 1993, 2026 Tim McCoy. The C scoring
engine in `src/` runs inside the app (built with `-DEZ_IOS`) and the SwiftUI front
end in `App/` supplies the command window.

Type `help` in the app for the topics and `help -all` for everything; this page is
organized the same way. Command history (the up and down buttons beside the
command field, the last 100 commands) is kept between launches.

## Background

In 1990 my preteen daughter started gymnastics at a local gym.  As she progressed in ability she started entering internal gym competitions. As the gym progressed they started entering meets with other clubs. Back then scoring was all done by hand or rudimentary spreadsheets.
EZScore began in 1993 as a gymnastics scoring program. It was birthed on Amiga, and transitioned to Apple Macintosh for portability, written and copyrighted by me. It scored competitions from a command line: events, divisions and teams were defined first, scores were typed against competitor numbers, and reports (standings, awards, labels, rosters) came out as text. I sold a few copies, and even went to other club locations to do scoring. Eventually my daughter stopped gymnastics and EZScore languished.

In 2026 the program was brought back and renamed EZScoring because it was changed to permit other points based competitions besides the original gymnastics. (see below)  EZScoring now uses a modern SQLite database with the '.ez2' extension but also accepts, imports and exports plain text files with the '.ez' extension, and is used for program templates and examples. Every meet is then converted '.ez2' for saves and reuse. It is both a native Mac app and iPad app built on the same scoring engine. Let me know if you learn about and use EZScoring.

## Your meets

- Meets are kept in the app's `Meets` folder, which the Files app shows under On
  My iPad > EZScoring > EZScoring > Meets. Meet files (`.ez`, `.ez2`) can be
  dragged in and out of it, or moved with Import and Export in the app.
- Backing up: deleting the app deletes its meets, templates and command history.
  Keep a copy first, using Export in the app or by dragging the files out of the
  Meets folder in Files. To restore, drag them back into that folder, or use
  Import and choose Meet (or Template). A device backup also restores them.
- The templates and examples are bundled in the app (`Seed/`) and copied into
  the data folder at launch; a file already there is never overwritten.
- Reports sent to the printer open the system print sheet.

## Build

`xcodegen generate`, then build the `EZScoring` scheme in Xcode (iPadOS 26). The
scoring engine in `src/` is shared with the Mac app (spurious-cox/EZScore); `make` builds it as a command-line program.

## What it can score

EZScoring scores any competition where each entrant gets a number score in a fixed
set of events and the highest total wins. Per-event ranks, team totals and tie
handling are built in.

Good fits: judged sports (gymnastics, diving, cheer and dance), target and
shooting sports, track and field combined events such as the decathlon (enter
each event's points; see the decathlon template and example), bowling and
golf-style rounds (entered so that higher is better), judged tasting and
showing contests (BBQ, chili, baking, wine, fairs, livestock, dog and horse
shows), talent shows, pageants, marching band, debate and speech meets, science
fairs, and quiz or trivia nights.

How it maps:

- **Divisions** are classes: age group, level or discipline.
- **Teams** are clubs, countries or schools; a team can have a coach.
- **Events** are rounds, judges or judging categories (up to 10 per meet).
- **Custom** is a free ID for each competitor, such as a licence or bib number:
  up to 6 letters and digits.

Limits: every competitor in a meet shares the same events; higher scores win;
there are no brackets, head-to-head matches, advance-to-finals rounds,
handicaps, time entry or event weighting.

## Setting up a meet: gymnastics as an example

A meet starts with its setup: events, divisions, teams and competitors. Here is a
women's artistic gymnastics meet.

    meet "Spring Classic - Women's Artistic"
    host "Riverside, CA"
    e 1 "Vault"
    e 2 "Bars"
    e 3 "Beam"
    e 4 "Floor"
    d 1 "Level 4" 100 0
    d 2 "Level 5" 100 100
    d 3 "Level 6" 100 200
    t 1 "Skyline Gymnastics" "Dana Whitaker"
    t 2 "Golden State Flyers" "Rob Escobar"
    method 0 3
    highscore 10
    c ab1 1 1 "Ann Lee"
    c ab2 2 2 "Bo Ray"
    save gym_women

The four events are vault, bars, beam and floor, in the order scores will be entered. Each level
is a division that holds 100 competitor numbers (Level 4 is 1 to 100, Level 5 is
101 to 200). `method 0 3` scores a team by its top 3 all-around totals, and
`highscore 10` makes 10 the highest valid score. `save gym_women` writes
`gym_women.ez2` to the `Meets` folder.

To reuse a setup, `TEMplate -save gymnastics` keeps the events, divisions, teams
and settings (no competitors or scores) as a template, and `TEMplate gymnastics`
starts the next meet from it. Gymnastics, cheer, diving, archery, shooting and
other ready-made templates are included; `TEMplate -list` shows them.
A line starting `#!` in a template is a note shown after it loads; a plain `#` line is skipped.

## How commands work

Every topic below is a command you can type, and `help <topic>` shows the same
text inside the program (`help -all` shows everything). Capital letters in a
name show the shortest spelling that works: `ROTAtion` can be typed `rota`.
Case does not matter. A command with a long and a one-character form shows the
short one in parentheses, such as `DIVision (d)`.

The reference is grouped by what you are doing:

1. [Getting around](#getting-around)
2. [Setting up a meet](#setting-up-a-meet)
3. [Competitors](#competitors)
4. [Entering and checking scores](#entering-and-checking-scores)
5. [Standings and reports](#standings-and-reports)
6. [Planning a meet](#planning-a-meet)
7. [Award labels](#award-labels)
8. [Printing and report files](#printing-and-report-files)
9. [Meet files and templates](#meet-files-and-templates)

## Getting around

### HELP, ? and HELPMode

`help [topic|-all]` lists the topics, shows one, or shows them all. `?` lists the
single-character commands (`# % / < > c d e t x`) with their usage. `HELPMode
[short|long]` chooses how much a topic prints: short shows the first sentence,
long (the default) the full text; with no word it toggles, and the choice is
remembered.

    help rotation
    helpm short

### AUTOhelp

`AUTOhelp [on|off]` when on (the default), a command given wrong or missing
arguments reports the error and then shows that command's topic. Off shows only
the error. With no argument it switches. Lasts for the session.

### Several commands on one line

Separate commands with `;`. A `;` inside quotes is part of the text. Each runs as
if typed alone, so an error in one does not stop the rest, and `quit` ends the
line.

    d ; t ; e

### Did you mean

A word that is neither a command nor a competitor name but is a slip or two away
from a command (a letter added, dropped, changed or two swapped) gets "Did you
mean ...?" and the corrected line is placed in the command line for resubmitting.
Nothing is run.

### # (comment)

`# <text>` is echoed and otherwise ignored, so it can label a block of commands in
a file or note something in a session.

### HIStory and %

`HIStory [n | text]` lists the commands you have typed (the last 100 are kept
between launches). The newest is 1 and is listed last; a number lists that many
of the newest, other text lists the commands containing it. `% <n>` puts command
number n in the command field, ready to edit; it is not run until you press
Return. The up and down arrows step through the history one command at a time.

    his 10
    his label
    % 3

### ALIAS and UNALIAS

`ALIAS [name [text]]` makes a short name for a command: no arguments lists the
aliases, a name alone shows it. A text that is a whole command needs no quotes
(`ALIAS tt t 1`); a partial command, or one that can take added syntax, needs
quotes with the trailing space kept (`ALIAS h "help "`). An alias may hold
several commands separated by `;` inside quotes. Aliases are saved with the meet
and in templates. `UNALIAS <name ...>` removes them.

### CURRent

`CURRent` displays every setting, one per line: autohelp, break, format,
defaultfile, helpfile, highscore, host, labelstyle, labelsheet, lowscore, meet,
method, print, printername, rotate, seed, screen, setup, skip, update and alias.
Nothing is changed.

### CREDits and ABout

`CREDits` shows the program credits. (`ABout` describes competitors, teams and
divisions; see [Standings and reports](#standings-and-reports).)

### SCREen

`SCREen [rows]` sets the rows shown before pausing. The default 999 means no pause;
`screen 24` restores the 1993 screenful-at-a-time behavior.

### HELPFile

`HELPFile [filename]` chooses the file `help` reads its topics from, so you can
try an edited copy. With no name it shows the current one.


### PURGE and QUIT

`PURGE` releases all meet data and `QUIT` leaves EZScoring. Both offer to save
first when the meet has changed.

### PASSword

`PASSword [text]` stores a password for the session. With no text it only says
whether one is defined. Nothing in the program asks for it yet, and it is not
saved with the meet.

## Setting up a meet

Define the events, divisions and teams first; competitors and scores refer to
them.

### MEET and HOST

`MEET ["title"]` sets the meet title printed at the top of reports; `HOST
["location"]` sets the host line printed under it. Put the text in quotes; with
no text each shows the current line. Both are saved with the meet and in
templates.

    meet "Spring Invitational"
    host "Mission Viejo Gym"

### e (EVent)

`e [<event#> <"title">]` defines or lists events (up to 10). `EVent` and `EVents`
are the long forms. Scores are entered against events in order: event 1 gets a
competitor's first score, event 2 the second, and so on.

    e 1 "Floor"
    event 2 "Vault"
    e

### d (DIVision)

`d [<div#>[.sub] <"title"> [limit [base]]]` defines, lists or reports divisions;
`DIVision` is the same command. A quoted title defines the division (or renames it,
if it exists): the number may carry a sub-division (2.1), `limit` is how many
competitor numbers the division holds and `base` the number before the first (100
100 gives 101 to 200). A later division with no base continues after the previous
one.

Without a title, `d` alone lists the divisions with their competitor counts and
visibility. `d <div#> [event#|-all] [-statistics]` (or part of a title) reports a
division: its competitors in place order with team, score and place (T marks a
tie). The default is the all around; give an event number for one event, or `-all`
for every event followed by the all around. `-statistics` adds the division's
statistics. A title must be in quotes; without quotes, the words after the number
are the options.

    d 1 "Level 1" 100 100
    division 2 "Level 2" 100 200
    d
    d 1 3
    division 1 -all -statistics

### t (TEAM)

`t [<team#> <"title"> ["info"]]` defines, lists or reports teams; `TEAM` is the
same command. A quoted title defines the team (or renames it, if it exists). The
info is the coach's name, optionally followed by an email address in angle
brackets, all inside the quotes; it is shown in the team report and saved with the
meet.

Without a title, `t` alone lists the teams with their competitor counts and team
scores. `t <#|name|code> [event#|-all] [-statistics]` reports a team: its members
by division, then all around, with each competitor's score and place. Give an event
number to show that event, or `-all` for every event followed by the all around.
`-statistics` adds the team's statistics. A title must be in quotes; without quotes,
the words after the team are the options.

    t 1 "Skyline Gymnastics" "Dana Whitaker <dana@example.com>"
    team 2 "Golden State Flyers" "Rob Escobar"
    t
    t 1 2
    team 1 -all -statistics

### RANGe

`RANGe` lists each division with the competitor numbers it covers, so you know
which numbers to give new competitors.

### METHod

`METHod [0|1|2 [count]]` sets how a team's score is built from its members; alone
it shows the current method. `count` is how many scores contribute (default 3).

| Method | Team score |
|--------|------------|
| 0 all around | the team's top `count` all-around totals |
| 1 event | for each event the team's top `count` scores, added |
| 2 modified | only the top `count`+1 all-around scorers are kept; then as method 1 |

Saved with the meet.

### HIGHscore

`HIGHscore [value]` sets the maximum valid score.

### LOWscore

`LOWscore [on|off]` makes the lowest score win, for events scored by time or
penalty points; alone it switches. Places, awards, labels and team totals rank the
lowest score first. A score of 0 means the competitor did not compete in that
event: it ranks last, earns no place, and counts as the high score in the all
around and in team totals (a team with fewer scores than its count is filled out
with the high score). Entered scores are never changed. Saved with the meet and
in templates.

### BREak

`BREak [on|off]` chooses how ties are numbered; alone it switches. On (the
default): tied competitors share a place and the next place is skipped, so 9.5 9.5
9.0 place 1st, 1st, 3rd. Off: the next place follows (1st, 1st, 2nd). Saved with
the meet and in templates.

### UPDAte

`UPDAte [n]` saves the working file automatically after every n score entries
(default 20); with no number it shows the setting. The save goes to the file `SAVe`
would use.

### FORMat

`FORMat [0|1|2]` sets the order competitors are written when a meet is saved in
the old text format: 0 original entry order, 1 grouped by team, 2 grouped by
division. It does not change what is displayed or printed.

### MAXimum

`MAXimum` shows the lengths that decide how wide reports are (meet title, host
line, longest competitor and team names) and the line widths that result. Use it
when a printed line is too wide for the page.

## Competitors

### c (COMP)

`c <custom#> <div#> <team#> <"name"> [comp#] [scores]` adds a competitor. `COMP`
is the long form.

| Part | Meaning |
|------|---------|
| `custom#` | a custom ID of up to 6 letters and digits (see `CUStom`) |
| `div#` | an existing division, such as 1 or 2.1 |
| `team#` | an existing team |
| `"name"` | the competitor's name, in quotes |
| `comp#` | the competitor number; leave it out and the next free number in the division's range is used |
| `scores` | optional event scores, entered from event 1 on |

A name already in the meet is not added twice: if its division or team differs it
is re-filed (reported as Moved), otherwise it is ignored.

    c ab1 1 1 "Ann Lee"
    comp ab2 1 1 "Bo Ray" 150 9.5 8.0

### CUStom

`CUStom [comp# [custom]]` sets or audits custom IDs. Longer IDs are cut off on the
right; shorter ones are padded in reports. `CUStom` alone lists competitors that
have none. An ID already given to another competitor is reported as a warning; it
is never refused.

### x (SCRatch)

`x <comp#>` removes a competitor and all their scores. `SCRatch` is the long form.
There is no confirmation and no undo; if you scratch the wrong one, `REAd` the
meet again (provided it has not been saved since).

    x 150
    scratch 150

### MOVe

`MOVe <comp#> <div#>[.sub]` moves a competitor to another division.

### / (search)

`[/] <text|comp#>` lists every competitor whose name contains the text, with
number, name, team and division. The slash is optional: text that is not a command
is searched for. The text must be at least two letters. A number alone is looked
up as a competitor number first; names are searched only if no competitor has it.

    / smith
    104

### HIDe and UNHIDe

`HIDe ?|-all|d <div#>...|t <team#>...|<comp#>...` hides competitors, teams or
divisions from reports, rosters, listings and team scores, for example to print
one team at a time. `HIDe ?` lists what is hidden (v visible, i hidden). `UNHIDe`
takes the same forms and shows them again.

    hide -all
    unhide t 3

## Entering and checking scores

### SCORE

`<comp#> <score> [score ...]` enters scores for a competitor; each score goes to
the competitor's next event. This is a data line, not a keyword.

Square brackets collect judges' scores: `<comp#> [ <judge> <judge> ... ]` enters
their average, to three decimals, as one event score. A competitor number alone
shows that competitor instead.

| Typed | Result |
|-------|--------|
| `214 9.7` | one score, 9.7 |
| `201 [9.7 9.4]` | one score, 9.55 |
| `213 8.5 8.6 8.7` | three events, one score each |
| `102 8.5 [8.6 8.7]` | event 1 is 8.5, event 2 is 8.65 |

### VERify

`VERify [-initialize]` lists, event by event, the visible competitors whose most
recent score entry was for that event, with their scores, so you can proof-read a
batch of entries against the score sheets. `-initialize` resets the markers so the
next entries start a fresh list.

### NONZeros

`NONZeros <n>` lists each visible competitor who does not have exactly n non-zero
event scores, with the number they do have. `NONZeros 6` on a six-event meet finds
anyone with a missing score.

### ZEROscores

`ZEROscores [d <div#>...|t <team#>...|<comp#>...]` sets every event score (and the
all around) to zero. Alone it covers everyone; otherwise only the divisions, teams
or competitors named. It shows how many competitors it will change and asks first.
Competitors, teams and divisions stay. `ZERO` is enough to type.

    zero d 1.0 2.0
    zero 104 105

## Standings and reports

`DIVision` (`d`) and `TEAM` (`t`) also report standings; they are described under
[Setting up a meet](#d-division).

### ABout

`ABout c|t|d <#>` displays everything about competitor, team or division `#`:
identity, members, scores and visibility.

### COACh

`COACh [team# [event#|-all]]` is the coach report for a team or all teams, always
listed by division. With an event number each division is ordered by that event;
otherwise every event is shown and each division is ordered by all around score,
highest first. Places are within each competitor's division.

### STATistics

`STATistics d <div#>[.sub] [event#]` and `STATistics t <team#> [event#]` show
division or team zero/value counts, sum, min, max, average, mode, median and
standard deviation. Without an event the all around is used.

### AWARD

`AWARD <div#>[.sub] <places> [event#]` prints the award standings for a division:
the top `places` finishers. With no event number every event and the all around
are printed; with one, only that event (the number one past the last event means
the all around).

    award 2 3

### FINAL

`FINAL [-0|-1|-2] [filename]` writes the meet report for every division that has
any score: `-0` one combined list, `-1` one line per competitor (default), `-2`
two lines.

### ROSter

`ROSter [-COLumns n] [-TOGether] [filename]` lists a team by team roster: each
team, then its competitors by number. With no file name it appears on the screen
(and the printer or print file while `PRInt` is on). `-COLumns n` (1 to 8) sets
the columns, filled top to bottom then across; on paper or in a file the default
is as many as fit the page, and a long roster continues on more pages. `-TOGether`
starts a team in the next column when it would not fit in the space left, so a
team that fits in one column is never split.

## Planning a meet

### INFOrmation

`INFOrmation [div ...|-all]` prints a table of how many competitors each team has
in the divisions you name, with totals, and an estimate of how many will compete
at once in each event and how many rotations of how many members that makes.

### MANual

`MANual [div ...]` prints blank score sheets for scoring by hand: one sheet per
division listing its competitors with an empty box under each event, headed by the
meet title and host.

### ROTAtion, ROTATE and SEED

`ROTAtion [div ...|-all] [-name]` builds a rotation schedule: competitors are mixed
with a random shuffle and dealt into groups, one per event start, so teams are
spread out and groups are balanced. Competitors are shown by number; `-name` adds
names. `ROTATE [n]` sets how many rotations are built (0 or less means one per
event). `SEED [n]` sets the starting number for the shuffle: the same seed gives
the same rotation, so keep the number to reproduce a printed one later.

## Award labels

`LABEL` and `ALABEL` make award labels; `LABELSTYLE` sets the text layout and
`LABELSHEET` prints on Avery sheets instead.

### LABEL

`LABEL <div#>[.sub] <places> [event#]` prints one label for each competitor placing
in the top `places`. With no event number labels are printed for every event and
the all around; ties at the last place are all included, and an event whose top
score is 0 prints no labels. Each label has five lines: the meet title, the host,
"competitor of team", "event: place score", and the division name.

    label 2 3

### ALABEL

`ALABEL <comp#> [event#]` prints award label(s) for one competitor.

### LABELSTYLE

`LABELSTYLE [columns [width [indent]]]` sets the text layout: labels across the
page, the width of each in characters, and how far in the first label starts. A
value of 0 leaves that setting alone; no values shows the layout.

### LABELSHEET

`LABELSHEet [<avery#> | custom ... | offset <dx> <dy> | -test | off]` prints on
Avery label sheets. Labels are drawn at their real positions on a Letter page and
printed from the `PRINTERNAME` printer (a file name saves a PDF).

| Sheet | Labels |
|-------|--------|
| 5160 | 30 address labels |
| 5163 | 10 shipping labels |
| 5395 | 8 name badge labels |

`custom` takes the labels across and down, the label width and height, the left
and top margins, and the spacing from one label to the next, all in inches.
`offset` moves the printing right and down by the given inches to line it up.
`-test` prints a page of numbered outlines: print it at 100% on plain paper and
hold it over a label sheet before using real labels. `off` returns to text lines.
`LABELSHEet` alone shows the sheet in use. Lasts for the session.

### SKIp

`SKIp [n]` skips n labels on the first label page, for a sheet already partly used.

## Printing and report files

### PRINTERNAME and PRInt

`PRINTERNAME [name|-list]` sets where print output goes. On the iPad, reports
sent to the printer open the system print sheet. Output is formatted for 8.5 x 11
portrait pages and prints when the job closes. Any other name is a file.

`PRInt [on|off [filename]]` toggles print echoing; with no argument it switches.
To print a report: pick the printer, `PRInt on`, run `COACh`, `AWARD`, `LABEL`,
`FINAL` or `ROSter` as usual, then `PRInt off`. Before any printer is chosen,
output goes to a file called `lpt1`.

    printername ET-3850
    print on
    coach 1
    print off

### SETup

`SETup [type margin lines page cols cond std]` sets the printer page.

### FOPen and FCLose

`FOPen [-APPend] <filename>` echoes report output to a file, as `PRInt` does for the
printer; `FCLose` closes it. An existing file is replaced only after you confirm;
`-APPend` adds to it instead. The `d`, `t` and `e` listings are echoed too. `FOPen`
never starts a print job.

## Meet files and templates

A meet is a SQLite database (`.ez2`). A `.ez2` may also be plain text in the command
format, which is how templates are saved; the older text format is `.ez`. Files live
in the `Meets` folder unless a path is given.

### REAd (<)

`REAd <file>` (or `< <file>`) loads a meet. Without a path the file is found in
the `Meets` folder; without an extension `.ez2` is tried, then `.ez`. A text meet is saved at
once as a `.ez2` of the same name, and that database becomes the file `SAVe`, `>`
and the quit prompt save into. `<` alone offers the last meet read or saved: it
shows `Did you mean "< name"` on the entry line, and Return reads it.

    < fullmeet
    read fullmeet
    <

### SAVe (>)

`SAVe [file]` (or `> [file]`) saves the meet. With a name the meet is written to
that file and, for a `.ez2`, that file becomes the one later saves go to. With no
name the working file is saved; if there is none you are asked for one. Without an
extension `.ez2` is added; a name ending `.ez` writes the old text format.

    > saturday
    save saturday
    >

### DEFAULTfile

`DEFAULTfile [filename]` sets the file `SAVe` and the quit prompt use when no name
is given. `REAd` and `SAVe` set it automatically, so you rarely need it.

### BACKup

`BACKup [file]` writes a copy of the meet to a `.bak` file. The working file does
not change. A bare name goes to the `Meets` folder; with no name the working file's name is
used. To restore, rename the `.bak` to `.ez2`.

### MATches, LISt and DELfile

`MATches` lists every saved meet with the time it was last saved (`yymmdd:hhmmss`),
its competitor count and title, marking the one you are working in. `LISt` lists
the stored meet files. `DELfile <file>` deletes one after you confirm.

### EXPort

`EXPort <file>` writes a tab-separated table of all data.

`EXPort -text [-NOSCores] [-NOSEtup] <file>` writes the meet as plain editable text;
name it `.ez2` to open it with `REAd`. `-NOSCores` leaves out the scores and
`-NOSEtup` the setup; both together make a competitors-only roster to load with `<`
onto a meet started from a template.

`EXPort -template [file]` writes the setup a template holds (no competitors or
scores). With no name it shows the template in use, or the setup that could be
saved as one.

### TEMplate

A template is a meet's setup (events, divisions, teams with coaches, competitor
format, aliases, title and high score) with no competitors, kept as plain text in
the `templates` folder.

| Command | Does |
|---------|------|
| `TEMplate <name>` | start a new meet from a template; the template file is never changed and the first `save` asks for a new name |
| `TEMplate` | show the template in use, or say none is defined and list the available ones |
| `TEMplate -list` | list the templates, marking the one in use |
| `TEMplate -show` | print the template in use |
| `TEMplate -save [name]` | write the current setup as a template (never competitors or scores); with no name update the template in use, after confirmation |
| `TEMplate -forget` | release the template in use |
| `TEMplate -delete <name>` | delete a template file, after confirmation |

A saved meet records its template's name. While a template is in use, `REAd` and `<`
load files normally: the file's setup overrules the template's where they differ.

### EXAmples

`EXAmples [name [-install]|-list]` lists the ready-made example meets in the `examples` folder;
`EXAmples <name>` shows one's setup and how many competitors it has, with how many
have scores. They are example templates with scores; nothing is loaded unless you add
`-install`, as in `EXAmples dressage -install`, which loads the example as a new meet
(the example file is unchanged; `SAVe <name>` saves the loaded meet as your own).

## Source

| File | Role |
|------|------|
| `src/ezscoring.h` | shared types, and `meet_state`: every shared variable, in the one struct `ez` |
| `src/ezscoring.c` | main program, start-up, command loop and dispatcher |
| `src/parse.c` | tokens, name search, aliases |
| `src/scoring.c` | divisions, teams, competitors, scores, places, team scores |
| `src/reports.c` | `STATistics`, `ZEROscores`, `ABOut`, member lists |
| `src/meetfile.c` | meet files: paths, saving, backups, reading, `LISt`, `DELete` |
| `src/templates.c` | templates and bundled examples |
| `src/editcmd.c` | `c d e t x # ?` edit commands |
| `src/keyword.c` | long-form keyword commands |
| `src/sendhelp.c` | help file loader and display |
| `src/ezstat.c` | statistics (mean, mode, median, deviation) |
| `src/srtprnt.c` | screen output, listings, final, award and roster reports, command files |
| `src/members.c` | competitor, division and team member lists |
| `src/sorting.c` | presorting and sorting |
| `src/labels.c` | award labels |
| `src/printer.c` | print queues, PDF delivery, opening the printer |
| `src/meettext.c` | meets and templates as text, the update file |
| `src/meetdb.c` | SQLite meet files |
| `src/cformat.c` | per-meet competitor entry format |
| `Engine/EZBridge.c` | bridge between the engine and the SwiftUI app |
| `App/*.swift` | the iPad command window |
