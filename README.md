# EZScoring: Meet Competitions (iPad)

An iPad port of EZScoring. The C scoring engine in `src/` runs inside the app
(built with `-DEZ_IOS`) and the SwiftUI front end in `App/` supplies the command
window.

- Build: `xcodegen generate`, then build the `EZScoring` scheme in Xcode (iPadOS
  26).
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
- The Mac sources are in `mac/`; the Mac Makefile still builds the command-line
  engine.

---

# EZScoring 2.0

Scoring for competitions on macOS. Copyright (c) 1993, 2026 Tim McCoy.

At the prompt, backspace, arrow keys and command history (up/down, the last 100
commands, kept between launches) work as in any modern shell.

## Commands

Type `help` for the topics, `help <topic>` for one, and `help -all` for
everything. The topics are, single character commands first; a command with both
a long and a single character form shows the single character in parentheses:

```
'#'                '%'                '/'                '?'
'ABout'            'ALABEL'           'ALIAS'            'AUTOhelp'
'AWARD'            'BACKup'           'BREak'            'COACh'
'COMP' ('c')       'CREDits'          'CURRent'          'CUStom'
'DEFAULTfile'      'DELfile'          'DIVision' ('d')   'EVent' ('e')
'EXAmples'         'EXPort'           'FCLose'           'FINAL'
'FOPen'            'FORMat'           'HELP'             'HELPFile'
'HIDe'             'HIGHscore'        'HIStory'          'HOST'
'INFOrmation'      'LABEL'            'LABELSHEET'       'LABELSTYLE'
'LISt'             'LOWscore'         'MANual'           'MATches'
'MAXimum'          'MEET'             'METHod'           'MOVe'
'NONZeros'         'PASSword'         'PRInt'            'PRINTERNAME'
'PURGE'            'QUIT'             'RANGe'            'REAd' ('<')
'ROSter'           'ROTATE'           'ROTAtion'         'SAVe' ('>')
'SCORE'            'SCRatch' ('x')    'SCREen'           'SEED'
'SETup'            'SKIp'             'STATistics'       'TEAM' ('t')
'TEMplate'         'TERMinal'         'UNALIAS'          'UNHIDe'
'UPDAte'           'VERify'
Enter 'help <topic>' for details on a topic, or 'help -all' for every topic.
```

Capital letters show the shortest spelling that works (`ROTAtion` can be typed
`rota`).

## What it can score

EZScoring scores any competition where each entrant gets a number score in a fixed
set of events and the highest total wins. Per-event ranks, team totals and tie
handling are built in.

Good fits: judged sports (gymnastics, diving, cheer and dance), target and
shooting sports, bowling and golf-style rounds (entered so that higher is
better), judged tasting and showing contests (BBQ, chili, baking, wine, fairs,
livestock, dog and horse shows), talent shows, pageants, marching band, debate
and speech meets, science fairs, and quiz or trivia nights.

How it maps:

- **Divisions** are classes: age group, level or discipline.
- **Teams** are clubs, countries or schools; a team can have a coach.
- **Events** are rounds, judges or judging categories (up to 10 per meet).
- **Custom** is a free ID for each competitor, such as a licence or bib number:
  up to 6 letters and digits.

Limits: every competitor in a meet shares the same events; higher scores win;
there are no brackets, head-to-head matches, advance-to-finals rounds,
handicaps, time entry or event weighting.

## Source

| File | Role |
|------|------|
| `src/ezscoring.c` | main program, command loop, meet files, templates, aliases |
| `src/editcmd.c` | `c d e t x # ?` edit commands |
| `src/keyword.c` | long-form keyword commands |
| `src/sendhelp.c` | help file loader and display |
| `src/ezstat.c` | statistics (mean, mode, median, deviation) |
| `src/srtprnt.c` | sorting, reports, awards, labels, roster, printing |
| `src/meetdb.c` | SQLite meet files |
| `src/cformat.c` | per-meet competitor entry format |
| `mac/EZScoringGUI.m` | the Mac window |

## Build and run

    make
    ./ezscoring [datafile]

## Install as a Mac app

    make install

builds `EZScoring.app` and copies it to `/Applications`. Double-clicking it opens
a native window: program output in a scrolling pane, a command field (up/down
arrows recall history). No Terminal is involved. The scoring engine runs in
`~/.EZScoring`, which is created if needed and is where meet files live. The help
file ships inside the app. Closing the window sends `quit` to the engine first,
so the save question appears in the window when there are unsaved changes.

The output pane can be copied with Edit > Copy All Output (Option-Command-C),
and any part of it can be selected and copied with Command-C. `TERMinal` chooses
where the command field sits (top, bottom or a separate window) and is
remembered.

Try, inside the program:

    < tests/meet.ez      load the sample meet
    help                 list all commands
    division 1 -all      standings for division 1, every event
    award 1 3            top-3 award standings
    final report.txt     write the meet report
    quit

## Entering data

- Setup: `e <#> "title"` defines events, `d <#.sub> "title" [range]` divisions,
  `t <#> "title" ["coach"]` teams;
  `c <custom> <div> <team> "name" [comp#] [scores]` (or `COMP`) adds a
  competitor. A name already in the meet is re-filed (`Moved`) when its division
  or team differs and ignored when it does not. `x <comp#>` (or `SCRatch`)
  scratches a competitor and `MOVe <comp#> <div>` changes a division.
- Scores: `<comp#> <score> [score ...]`; each score goes to the competitor's
  next event. Square brackets average judges' scores: `104 [ 8.5 8.7 ]`
  enters 8.600. A competitor number alone shows that competitor. `HELPMode` toggles short (first sentence) and long help. `ZEROscores` (everyone, or `d`/`t`/competitor numbers) clears scores after asking. `VERify` and `NONZeros` check that scores are complete, and
  `UPDAte <n>` saves the working file automatically every n score entries.
- Lists: `d`, `t` and `e` list divisions, teams (with coaches) and events;
  `d <#>`, `t <#>` and `ABout c|t|d <#>` show members.
- Search: `/ <text>` lists competitors whose name contains the text. The slash
  is optional, the text must be at least two letters, and a lone number is
  looked up as a competitor number first. Text that is not a command is searched
  for.
- Several commands can be typed on one line separated by `;`. A `;` inside
  quotes is part of the text. Each runs as if typed alone, so an error in one
  does not stop the rest, and `quit` ends the line.
- `ALIAS` makes short names for commands; quote a text that is only the start of
  a command and keep its trailing space (`ALIAS h "help "`). Aliases are saved
  with the meet and in templates.
- `HIDe` and `UNHIDe` hide and show competitors, teams or divisions (`-all`,
  `d`, `t` or competitor numbers; `HIDe ?` lists what is hidden). Hidden ones
  are left out of reports, rosters, listings and team scores.
- `PURGE` and `QUIT` offer to save after any change to the meet.
- `PRInt`, `AUTOhelp` and `BREak` with no argument switch on or off; `on` or
  `off` sets them. `BREak` chooses how ties are numbered (1,1,3 or 1,1,2).
- `HIStory` lists the commands you have typed (the last 100 are kept), numbered
  from 1 for the newest, which is listed last; `HIS 10` lists the ten newest and
  `HIS label` those containing "label". `% 3` puts command number 3 in the
  command field. The up and down arrows step through the history one command at
  a time.
- `LOWscore on` makes the lowest score win (events scored by time or penalty
  points): places, awards, labels and team totals rank the lowest score first. A
  score of 0 means the competitor did not compete in that event; it ranks last,
  earns no place, and counts as the high score in the all around and in team
  totals. Entered scores are never changed. The setting is saved with the meet
  and in templates.
- `LABELSHEet 5395` (also `5160` and `5163`, or `custom` for any grid) makes
  `LABel` fill Avery label sheets: each label is drawn at its place on a Letter
  page and printed from the `PRINTERNAME` printer (a file name saves a PDF; on
  the iPad the print sheet opens). `LABELSHEet -test` prints a page of numbered
  outlines to check against a real sheet, `offset` nudges the alignment, and
  `SKIp` counts spots already used. `LABELSHEet off` returns to text lines.
- An unchanged definition or setting (an identical event, division, team, title
  or setting typed again) is accepted without a message.

## Meets and templates

- A meet is a SQLite database (`.ez2`); a `.ez2` may also be plain text in the
  command format, which is how templates are saved. `SAVe [file]` and
  `REAd <file>` (also `>` and `<`) keep meets in `~/.EZScoring` unless a path is
  given; `REAd` tries `.ez2`, then the text `.ez`. Reading a text meet saves it
  at once as a `.ez2` of the same name. `<` alone offers the last meet read or
  saved on the entry line; Return reads it. After a read, `save` alone (and the quit
  prompt) saves into that database; with none, `save` asks for a name. A name
  ending `.ez` writes the text format. `SAVe <name>` makes that database the one
  later saves go to.
- `BACKup [file]` writes a copy of the meet to a `.bak` file (a bare name goes
  to `~/.EZScoring`; no name uses the working file's name). The working file does
  not change; rename the `.bak` to `.ez2` to open it.
- `MATches` lists every saved meet with the time it was last saved
  (`yymmdd:hhmmss`), its competitor count and title, marking the one you are
  working in. `LISt` and `DELfile` list and delete stored files.
- `EXPort <file>` writes a tab-separated table.
  `EXPort -text [-NOSCores] [-NOSEtup] <file>` writes the meet as plain,
  editable text; name it `.ez2` to open it with `REAd`. `-NOSCores` drops the
  scores and `-NOSEtup` drops the setup; with both you get a competitors-only
  roster to load with `<` onto a meet started from a template.
  `EXPort -template [file]` writes the setup a template holds (no competitors or
  scores); with no name it shows the template in use, or, if none is defined,
  the setup that could be saved as one.
- `TEMplate <file>` starts a new meet from a template: any meet file (`.ez2` or
  `.ez`), normally one saved without competitors, looked up in
  `~/.EZScoring/templates` first. Its events, divisions, teams (with coaches),
  competitor format, aliases, title and high score come with it, the template
  file is never changed by using it, and the first `save` asks for a new name.
  `TEMplate` alone prints the template in use or, if none is defined, says so
  and lists the templates available; `TEMplate -list` always lists them.
  `TEMplate -save <name>` makes a template from the current meet's setup as a
  plain text file with the `.ez2` extension (never its competitors or scores);
  with no name it updates the template in use, after confirmation.
  `TEMplate -forget` releases the template in use; `TEMplate -delete <name>`
  deletes a template file after confirmation. The saved meet records the
  template's name. While a template is in use, `REAd` and `<` load a file
  normally: its setup overrules the template's where they differ.
- A word that is neither a command nor a competitor name but is a slip or two
  away from a command (a letter added, dropped, changed or two swapped) gets
  "Did you mean ...?" and the corrected line is placed in the command line for
  resubmitting; nothing is run.
- `EXAmples` lists the ready-made example meets in `~/.EZScoring/examples`;
  `EXAmples <name>` shows one's setup and how many competitors it has, with how
  many have scores. They are example templates with scores; nothing is loaded.
- Starting a second EZScoring in the same directory warns that the data file is in
  use (a lock on `.ezscoring.lock`, released automatically when the first one
  ends).

## Reports and printing

- Printing goes to the printer last chosen with `PRINTERNAME`, which is
  remembered between sessions; before any choice, output goes to a file called
  `lpt1`. The name `printer` pipes print output to the macOS print spooler
  formatted for 8.5 x 11 portrait pages: `PRInt on`, a report such as `coach 1`,
  then `PRInt off`, or `final printer`. Pages print when the job closes.
  `printername <queue>` selects a system print queue by name, spelled loosely
  (`printername ET-3850`); `printername -list` shows the queues.
- `FOPen [-APPend] <file>` echoes report output to a file and `FCLose` closes
  it; `-APPend` adds to an existing file instead of replacing it. The `d`, `t`
  and `e` listings are echoed too. `FOPen` never starts a print job; the printer
  is `PRInt`.
- `FINAL [-0|-1|-2] [file]` writes the meet report for every division that has
  any score: `-0` one combined list, `-1` one line per competitor (default),
  `-2` two lines.
- `ROSter [-COLumns n] [-TOGether] [file]` lists a team by team roster on the
  screen (and the printer while `PRInt` is on), or into a file. `-COLumns n`
  sets 1 to 8 columns; on paper the default is as many as fit the page, and long
  rosters continue on more pages. `-TOGether` starts a team in the next column
  when it would not fit in the space left, so a team that fits in one column is
  never split.
- `AWARD`, `LABEL`, `ALABEL`, `STATistics`, `DIVision`, `TEAM`, `COACh` and
  `ROTAtion` produce the other reports; `help -all` lists every command.
