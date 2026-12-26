; SpIDE form
form edit "Settings" dialog 424 336
label l1 16 18 112 16 "Name:"
edit name 136 16 272 16 "" max=40
label l2 16 44 112 16 "Kickstart:"
combo kick 136 42 184 18 "1.2\n1.3\n2.04\n2.05\n3.0\n3.1" hint="Its file has to be in the folder KICK, whatever it is called"
label l3 16 72 112 16 "First disk:"
edit disk0 136 70 224 16 "" max=120
button pick0 368 68 40 20 "..." click=on_pick0
label l4 16 98 112 16 "Second disk:"
edit disk1 136 96 224 16 "" max=120
button pick1 368 94 40 20 "..." click=on_pick1
label l5 16 124 112 16 "Hard disk:"
edit folder 136 122 224 16 "" max=120 hint="A folder or an .HDF file that the Amiga has as its drive DH0:"
button pick2 368 120 40 20 "..." click=on_pick2
label l6 16 152 112 16 "Joystick:"
combo joy 136 150 272 18 "None: two mice, or nothing\nJoystick, arrow keys and Alternate"
label l7 16 180 112 16 "Processor:"
combo exact 136 178 272 18 "Fast\nCompatible, for games\nExact to the cycle: slow" hint="Only the 68000 of the Amiga 500 can be exact"
label l8 16 208 112 16 "More memory:"
combo fast 136 206 104 18 "None\n1 MB\n2 MB\n4 MB\n8 MB"
check sound 16 238 160 16 "Sound"
check quick 184 238 224 16 "Fast disk drives"
check card 16 262 392 16 "Graphics card, for Picasso96 (68020 and up)" hint="Needs Picasso96 with the uaegfx monitor on the Amiga's hard disk"
button ok 104 296 96 20 "OK" default close click=on_edit_ok
button cancel 224 296 96 20 "Cancel" cancel close
