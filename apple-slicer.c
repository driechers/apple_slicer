#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <peekpoke.h>
#include <conio.h>

void (*xent1)(void) = (void*)0x6000;
char *tdat = (void*)0x80fb;

char scene[] = {
    0x10,                                     // Initialize the Apple II screen
    0x08, 0x00,                               // Clear screen
    0x05, 0x00, 0x00, 0x00, 0x04, 0x00, 0xfc, // Camera Location in space X, Y, Z
    0x20, 0x00, 0x00,                         // Camera Pitch, Bank, Heading
    0x13, 0xff,                               // Independent Object Call (Projected)
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,       // Location in space X, Y, Z
    0x00, 0x00, 0x00,                         // Pitch, Bank, Heading
    0xde, 0xad,                               // Uninitalized object address [14]
    0x79                                      // End of Array
};

// TODO change this to load from file
char cube[] = {
    // Cube
    0x01, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, // Line 1 start
    0x02, 0x00, 0x01, 0x00, 0xff, 0x00, 0xff, // Line 1 continue
    0x02, 0x00, 0x01, 0x00, 0x01, 0x00, 0xff, // Line 2 continue
    0x02, 0x00, 0xff, 0x00, 0x01, 0x00, 0xff, // Line 3 continue
    0x02, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, // Line 4 continue
    0x02, 0x00, 0xff, 0x00, 0xff, 0x00, 0x01, // Line 5 continue
    0x02, 0x00, 0x01, 0x00, 0xff, 0x00, 0x01, // Line 6 continue
    0x03, 0x00, 0x01, 0x00, 0xff, 0x00, 0xff, // Line 7 ray
    0x02, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, // Line 8 continue
    0x03, 0x00, 0x01, 0x00, 0x01, 0x00, 0xff, // Line 9 ray
    0x02, 0x00, 0xff, 0x00, 0x01, 0x00, 0x01, // Line 10 continue
    0x03, 0x00, 0xff, 0x00, 0x01, 0x00, 0xff, // Line 11 ray
    0x02, 0x00, 0xff, 0x00, 0xff, 0x00, 0x01, // Line 12 continue
    // Edge line
    // 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x03, // Line 13 start
    // 0x02, 0x00, 0x00, 0x80, 0x00, 0x00, 0x03, // Line 13 continue
    0x79                                      // End of Array
};

void set_hgr(void) {
    POKE(0xC050, 0); // Graphics mode ON (Text OFF)
    POKE(0xC052, 0); // Full screen graphics (Mixed text OFF; use 0xC053 for 4 lines of text at bottom)
    POKE(0xC054, 0); // Display Page 1 (use 0xC055 for Page 2)
    POKE(0xC057, 0); // Hi-Res mode ON (Lo-Res OFF)
}

void set_text(void) {
    POKE(0xC051, 0); // Text mode ON
}

void init(void)
{
	FILE *f;

	printf("Loading A2-3D2 ...\n");

	// Hardcoded read of library
	f = fopen("A2-3D2", "r");
	fread((void *)0x6000, 8443, 1, f);
	fclose(f);
}

void slice(void)
{
	// TODO Decide, should we render one layer at a time and remake the object buffer each layer or build a whole scene?
	// TODO Define a plane along x,z axis (y and z are swapped from printer at the bottom most point of the object
	// TODO loop through each layer incrementing plane's Y by layer height
	// TODO at each layer, draw lines that are fully contained on the plane
	// TODO at each layer, determine what lines cross the plane
	// TODO for each crossing line, draw the points where the line crossess the plane
}

int main(void)
{
	char c;

	init();
	//set_hgr();
	printf("\n\n\nESC to exit\nJ / K to rotate");
	// Certainly there is a better way
	memcpy(tdat, scene, sizeof(scene));

	// Initialize Object Pointer
	tdat[24] = (uint16_t)cube & 0xff;
	tdat[25] = ((uint16_t)cube >> 8) & 0xff;

	do {
		xent1();

		c = cgetc();

		if (c == 'J' || c == 'j')
			tdat[23] += 8;
		else if (c == 'K' || c == 'k')
			tdat[23] -= 8;
		// TODO S for slice
		// TODO ? for help
	}
	while (c != CH_ESC);

	return 0;
}
