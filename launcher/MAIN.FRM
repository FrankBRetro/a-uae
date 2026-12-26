; SpIDE form
form main "A-UAE" window 440 248 sizable remember open=on_open done=on_done drop=on_drop
toolbar bar 0 0 440 24 "=PLAY.IMG ~Start\n=OPEN.IMG ~Start a disk (.ADF)\n-\n=NEW.IMG ~New Amiga\n=EDIT.IMG ~Settings" across=stretch click=on_bar
table list 8 30 424 128 "Amiga:24\nKickstart:10\nFirst disk:16" across=stretch down=stretch click=on_list change=on_pick hint="Double click starts it"
label what 8 166 424 16 "" across=stretch down=bottom
label roms 8 186 424 16 "" across=stretch down=bottom
button go 8 214 96 22 "Start" default down=bottom click=m_start
button set 112 214 104 22 "Settings..." down=bottom click=m_edit
