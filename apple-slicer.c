#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <peekpoke.h>
#include <conio.h>

// Notes:
// 	Sublogic coordinates swap Y and Z form how we normally think about it in 3d printing
// 	Sublogic uses two's compliment 16 bit integers for coordinates.
// 	For now assume 10units == 1mm

#define CMD_PNT   0x00
#define CMD_SPNT  0x01
#define CMD_CPNT  0x02
#define CMD_RAY   0x03
#define CMD_CLPSW 0x04
#define CMD_EYE   0x05
#define CMD_LIN2D 0x06
#define CMD_DISP  0x07
#define CMD_ERAS  0x08
#define CMD_DRAW  0x09
#define CMD_PNT2D 0x0a
#define CMD_JMP   0x0b
#define CMD_LMODE 0x0c
#define CMD_ARRAY 0x0d
#define CMD_SCRSZ 0x0e
#define CMD_FIELD 0x0f
#define CMD_INIT  0x10
#define CMD_NOP   0x11
#define CMD_STCOL 0x12
#define CMD_ICALL 0x13
#define CMD_EOF   0x79

#define SIZE_PNT   7
#define SIZE_SPNT  7
#define SIZE_CPNT  7
#define SIZE_RAY   7
#define SIZE_CLPSW 2
#define SIZE_EYE   10
#define SIZE_LIN2D 5
#define SIZE_DISP  2
#define SIZE_ERAS  2
#define SIZE_DRAW  2
#define SIZE_PNT2D 3
#define SIZE_JMP   3
#define SIZE_LMODE 2
#define SIZE_ARRAY 3
#define SIZE_SCRSZ 5
#define SIZE_FIELD 7
#define SIZE_INIT  1
#define SIZE_NOP   1
#define SIZE_STCOL 2
#define SIZE_ICALL 13

void (*xent1)(void) = (void*)0x6000;
char *tdat = (void*)0x80fb;

char scene[] = {
    CMD_INIT,                                      // Initialize the Apple II screen
    CMD_ERAS,  0x00,                               // Clear screen
    CMD_EYE,   0x00, 0x00, 0x00, 0x04, 0x00, 0xfc, // Camera Location in space X, Y, Z
         0x20, 0x00, 0x00,                         // Camera Pitch, Bank, Heading
    CMD_ICALL, 0xff,                               // Independent Object Call (Projected)
         0x00, 0x00, 0x00, 0x00, 0x00, 0x00,       // Location in space X, Y, Z
         0x00, 0x00, 0x00,                         // Pitch, Bank, Heading
         0xde, 0xad,                               // Uninitalized object address [24]
    CMD_EOF
};

// TODO change this to load from file
char cube[] = {
    // Cube
    CMD_SPNT, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, // Line 1 start
    CMD_CPNT, 0x00, 0x01, 0x00, 0xff, 0x00, 0xff, // Line 1 continue
    CMD_CPNT, 0x00, 0x01, 0x00, 0x01, 0x00, 0xff, // Line 2 continue
    CMD_CPNT, 0x00, 0xff, 0x00, 0x01, 0x00, 0xff, // Line 3 continue
    CMD_CPNT, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, // Line 4 continue
    CMD_CPNT, 0x00, 0xff, 0x00, 0xff, 0x00, 0x01, // Line 5 continue
    CMD_CPNT, 0x00, 0x01, 0x00, 0xff, 0x00, 0x01, // Line 6 continue
    CMD_RAY,  0x00, 0x01, 0x00, 0xff, 0x00, 0xff, // Line 7 ray
    CMD_CPNT, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, // Line 8 continue
    CMD_RAY,  0x00, 0x01, 0x00, 0x01, 0x00, 0xff, // Line 9 ray
    CMD_CPNT, 0x00, 0xff, 0x00, 0x01, 0x00, 0x01, // Line 10 continue
    CMD_RAY,  0x00, 0xff, 0x00, 0x01, 0x00, 0xff, // Line 11 ray
    CMD_CPNT, 0x00, 0xff, 0x00, 0xff, 0x00, 0x01, // Line 12 continue
    CMD_EOF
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

// Iterate through object until EOF and return the lowest value on the Y access and the highest
// return the number of lines+rays in object
int16_t bounds_y(char *object, int16_t *min_y, int16_t *max_y)
{
	int16_t lines = 0, y=0;
	while(*object != CMD_EOF) {
		switch(*object) {
			// TODO support all the commands at least for sizing
			case CMD_PNT:
				object += SIZE_PNT;
				break;
			case CMD_SPNT:
				y = (int16_t)((object[4] << 8) | object[3]);

				if(y < *min_y)
					*min_y = y;
				if(y > *max_y)
					*max_y = y;

				object += SIZE_SPNT;
				break;
			case CMD_CPNT:
				y = (int16_t)((object[4] << 8) | object[3]);

				if(y < *min_y)
					*min_y = y;
				if(y > *max_y)
					*max_y = y;

				lines++;
				object += SIZE_CPNT;
				break;
			case CMD_RAY:
				y = (int16_t)((object[4] << 8) | object[3]);

				if(y < *min_y)
					*min_y = y;
				if(y > *max_y)
					*max_y = y;

				lines++;
				object += SIZE_RAY;
				break;
		}
	}
	return lines;
}

// TODO get the start and end of the next line or ray after provided nth line and return the next line number, 0 if complete
// when 0 is returned the function does not update the passed objects
uint16_t get_line(char *object, uint16_t n,
		int16_t *s_x, int16_t *s_y, int16_t *s_z,
		int16_t *e_x, int16_t *e_y, int16_t *e_z)
{
	// TODO optimize this with use of statics and incrementing n check
	return 0;
}

void slice(char *object)
{
	// Render one layer at a time
	// Hardcoded buffer size for now
	static char layer[2048];
	int16_t l_y = 0, min_y=0, max_y=0, lines=0;
	int16_t const layer_height = 1;
	int16_t *end_pos;

	// Perform first pass of object to determine number of commands and vertical bounds
	lines = bounds_y(object, &min_y, &max_y);
	// TODO clear screen on first frame of slice. Modify scene to use NOPs 0x11 instead of clear screen
	//
	end_pos = malloc(lines * sizeof(int16_t) * 2);

	// l_y defines a plane along x,z axis this plane is the cross section slicer
	for(l_y = min_y; l_y <= max_y; l_y++) {
		// TODO loop over each line command
		// TODO get the Y height of line / rays
		// TODO divide by layer height -> number layers per line
		// TODO divide X and Z length number layers per line if zero make a point else draw a line
		// TODO if line, draw section and save end_x and end_z to end_pos. Smarter way?
		// TODO draw frame.
	}

	free(end_pos);

	// TODO restore scene clear screen commands
}

int main(void)
{
	char c;
	int16_t lines=0, min_y=0, max_y=0;


	init();
	//set_hgr();
	printf("\n\n\nESC to exit\nJ / K to rotate");
	lines = bounds_y(cube, &min_y, &max_y);
	printf("\nlines %d min %d, max %d\n", lines, min_y, max_y);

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
