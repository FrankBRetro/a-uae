; SpIDE form
form main "A-UAE" window 472 316 remember front=on_front open=on_open done=on_done drop=on_drop
toolbar bar 0 0 472 24 "=PLAY.IMG ~Start\n=OPEN.IMG ~Start a disk (.ADF)\n-\n=NEW.IMG ~New Amiga\n=EDIT.IMG ~Settings" across=stretch click=on_bar
table list 8 30 456 176 "Amiga:28\nKickstart:10\nFirst disk:16" click=on_list change=on_pick hint="Double click starts it"
label what 8 214 456 16 ""
label roms 8 234 456 16 ""
label state 8 254 456 16 ""
button go 8 282 96 22 "Start" default click=m_start
button set 116 282 104 22 "Settings..." click=m_edit
