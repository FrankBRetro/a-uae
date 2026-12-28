; SpIDE form
form edit "Settings" dialog 424 330
label l1 16 12 112 16 "Name:"
edit name 136 10 272 16 "" max=40
label l2 16 37 112 16 "Kickstart:"
combo kick 136 35 184 18 "1.2\n1.3\n2.04\n2.05\n3.0\n3.1" hint="Its file has to be in the folder KICK, whatever it is called"
label l3 16 62 112 16 "First disk:"
edit disk0 136 60 224 16 "" max=120
button pick0 368 58 40 20 "..." click=on_pick0
label l4 16 87 112 16 "Second disk:"
edit disk1 136 85 224 16 "" max=120
button pick1 368 83 40 20 "..." click=on_pick1
label l5 16 112 112 16 "Hard disk:"
edit folder 136 110 224 16 "" max=120 hint="A folder or an .HDF file that the Amiga has as its drive DH0:"
button pick2 368 108 40 20 "..." click=on_pick2
label l6 16 137 112 16 "Joystick:"
combo joy 136 135 272 18 "None: two mice, or nothing\nJoystick, arrow keys and Alternate"
label l7 16 162 112 16 "Processor:"
combo exact 136 160 272 18 "Fast\nCompatible, for games\nExact to the cycle: slow" hint="Only the 68000 of the Amiga 500 can be exact"
label l9 16 187 112 16 "Pictures:"
combo frames 136 185 272 18 "All, 50 a second\nEvery second one\nEvery third one\nEvery fourth one" hint="Leave some out if picture and sound do not stay together"
label l10 16 212 112 16 "Sound:"
combo sound 136 210 272 18 "None\n16 kHz: the least to do\n25 kHz\n49 kHz: the best" hint="Less is quicker"
label l8 16 237 112 16 "More memory:"
combo fast 136 235 104 18 "None\n1 MB\n2 MB\n4 MB\n8 MB"
check quick 264 237 144 16 "Fast disk drives"
check card 16 264 392 16 "Graphics card, for Picasso96 (68020 and up)" hint="Needs Picasso96 with the uaegfx monitor on the Amiga's hard disk"
button ok 104 296 96 20 "OK" default close click=on_edit_ok
button cancel 224 296 96 20 "Cancel" cancel close
