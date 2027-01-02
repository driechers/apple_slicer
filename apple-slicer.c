#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <peekpoke.h>

// Notes:
// 	Sublogic coordinates swap Y and Z form how we normally think about it in 3d printing
// 	Sublogic uses two's compliment 16 bit integers for coordinates.
// 	For now assume 10units == 1mm

#define MIN_WIDTH 20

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

// Get the start and end of the next line or ray after provided nth line and return the next line number
// At EOF, 0 is returned and line points are not provided.
uint16_t get_line(char *object, uint16_t n,
		int16_t *s_x, int16_t *s_y, int16_t *s_z,
		int16_t *e_x, int16_t *e_y, int16_t *e_z)
{
	// Optimize with statics
	static char *obj;
	static uint16_t line = 0;
	static int16_t x,y,z;

	if(n != line || n == 0) {
		line = n;
		obj = object;
	}

	// TODO incriment line count and only return once met
	while (1) {
		switch(*obj) {
			// TODO support all the commands at least for sizing
			case CMD_PNT:
				// Skip
				obj+= SIZE_PNT;
				break;
			case CMD_SPNT:
				// Set start point
				x = (int16_t)((obj[2] << 8) | obj[1]);
				y = (int16_t)((obj[4] << 8) | obj[3]);
				z = (int16_t)((obj[6] << 8) | obj[5]);

				// Keep Going
				obj+= SIZE_SPNT;
				break;
			case CMD_CPNT:
				// Output start point
				*s_x = x;
				*s_y = y;
				*s_z = z;

				// Set start point for next call
				x = (int16_t)((obj[2] << 8) | obj[1]);
				y = (int16_t)((obj[4] << 8) | obj[3]);
				z = (int16_t)((obj[6] << 8) | obj[5]);

				// Output end point
				*e_x = x;
				*e_y = y;
				*e_z = z;

				obj+= SIZE_CPNT;
				return ++line;
			case CMD_RAY:
				// Output start point
				*s_x = x;
				*s_y = y;
				*s_z = z;

				// Do not update start point for rays

				// Output end point
				*e_x = (int16_t)((obj[2] << 8) | obj[1]);
				*e_y = (int16_t)((obj[4] << 8) | obj[3]);
				*e_z = (int16_t)((obj[6] << 8) | obj[5]);

				obj+= SIZE_RAY;
				return ++line;
			case CMD_EOF:
				return 0;
		}
	}
}

uint16_t isqrt16(uint16_t n) {
    uint16_t root = 0;
    uint16_t bit = 1UL << 14; // Highest power of 4 <= UINT16_MAX

    while (bit > n) {
        bit >>= 2;
    }

    while (bit != 0) {
        if (n >= root + bit) {
            n -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return root;
}

// Pack line data into objbuf and return how many bytes were added
uint16_t create_line(char *objbuf,
		int16_t s_x, int16_t s_y, int16_t s_z,
		int16_t e_x, int16_t e_y, int16_t e_z)
{
	objbuf[0] = CMD_SPNT;
	objbuf[1] = (uint16_t)s_x & 0xff;
	objbuf[2] = (uint16_t)s_x >> 8;
	objbuf[3] = (uint16_t)s_y & 0xff;
	objbuf[4] = (uint16_t)s_y >> 8;
	objbuf[5] = (uint16_t)s_z & 0xff;
	objbuf[6] = (uint16_t)s_z >> 8;

	objbuf[7] = CMD_CPNT;
	objbuf[8] = (uint16_t)e_x & 0xff;
	objbuf[9] = (uint16_t)e_x >> 8;
	objbuf[10] = (uint16_t)e_y & 0xff;
	objbuf[11] = (uint16_t)e_y >> 8;
	objbuf[12] = (uint16_t)e_z & 0xff;
	objbuf[13] = (uint16_t)e_z >> 8;

	return SIZE_SPNT + SIZE_CPNT;
}

int line_in_layer( int16_t l_y, int16_t layer_height,
		int16_t s_x, int16_t s_y, int16_t s_z,
		int16_t e_x, int16_t e_y, int16_t e_z)
{
	// Line is on layer directly or crosses layer
	if ((s_y <= l_y) && (e_y >= l_y) )
		return 1;
	if ((e_y <= l_y) && (s_y >= l_y) )
		return 1;

	// Line height is less than a layer
	if(abs(e_y - s_y) < layer_height)
	{
		// TODO untested
		// Line is above this layer y but below next layer y
		if((e_y >= l_y) && (e_y < l_y + layer_height))
			return 1;
	}

	return 0;
}

void slice(char *object)
{
	// Render one layer at a time
	// Hardcoded buffer size for now
	static char layer[512];
	int16_t l_y = 0, min_y=0, max_y=0, lines=0;
	int16_t const layer_height = 1;
	uint16_t *layers_drawn;

	int16_t s_x, s_y, s_z, e_x, e_y, e_z, m_x, m_z;
	uint16_t line = 0;

	// Perform first pass of object to determine number of commands and vertical bounds
	lines = bounds_y(object, &min_y, &max_y);
	layers_drawn = malloc(lines * sizeof(uint16_t));
	memset(layers_drawn, 0, lines*sizeof(uint16_t));

	// Replace scene object reference with layer reference
	tdat[24] = (uint16_t)layer & 0xff;
	tdat[25] = ((uint16_t)layer >> 8) & 0xff;

	// l_y defines a plane along x,z axis this plane is the cross section slicer
	for(l_y = min_y; l_y <= max_y; l_y+=layer_height) {
		// Blank the layer in case we draw nothing
		char *layerp = layer;
		*layerp = CMD_EOF;

		while ( line = get_line(object, line,
					&s_x, &s_y, &s_z,
					&e_x, &e_y, &e_z)) {
			int16_t layers_in_line;

			// Don't draw lines not in this layer
			if(!line_in_layer(l_y, layer_height,
						s_x, s_y, s_z,
						e_x, e_y, e_z))
				continue;

			layers_in_line = (abs(e_y - s_y) / layer_height) + 1;


			// TODO bounds check layer and use malloc/realloc dont forget to reassign tdat pointer after realloc
			// Layer line size
			m_x = (e_x - s_x) / layers_in_line;
			m_z = (e_z - s_z) / layers_in_line;

			if(m_x || m_z) {
				int16_t l_s_x, l_s_z;
				// Get layer line magnitude
				int16_t m_c = isqrt16(((uint16_t)(m_x*m_x) + (uint16_t)(m_z*m_z)));
				if(!m_c)
					m_c = 1;

				// scale m_x, m_z to minimum size
				if(m_c < MIN_WIDTH) {
					m_x *= MIN_WIDTH / m_c;
					m_z *= MIN_WIDTH / m_c;
				}

				l_s_x = s_x + layers_drawn[line]*m_x;
			        l_s_z = s_z + layers_drawn[line]*m_z;

				// Make the line
				// FIXME These all seem to shoot off screen on one side.
				layerp += create_line(layerp, l_s_x, l_y, l_s_z,
						l_s_x + m_x, l_y, l_s_z + m_z);
				layers_drawn[line]++;
				printf("A");
			}
			else {
				// Make the line at minimum size along x
				// FIXME this is not visible
				layerp += create_line(layerp, e_x, e_y, e_z,
						e_x + MIN_WIDTH, e_y, e_z);
				printf("B");
			}
		}

		// Complete and draw layer
		*layerp = CMD_EOF;
		xent1();
		// Keep clear screen on first frame of slice.
		// Modify scene to use NOPs 0x11 instead of clear screen
		tdat[1] = CMD_NOP;
		tdat[2] = CMD_NOP;
	}

	free(layers_drawn);

	printf("\nPress any key to continue\n");
	cgetc();

	// Restore scene clear screen commands
	tdat[1] = CMD_ERAS;
	tdat[2] = 0;

	// Restore object
	tdat[24] = (uint16_t)object & 0xff;
	tdat[25] = ((uint16_t)object >> 8) & 0xff;
}

void set_hgr(void) {
    POKE(0xC050, 0); // Graphics mode ON (Text OFF)
    POKE(0xC052, 0); // Full screen graphics (Mixed text OFF; use 0xC053 for 4 lines of text at bottom)
    POKE(0xC054, 0); // Display Page 1 (use 0xC055 for Page 2)
    POKE(0xC057, 0); // Hi-Res mode ON (Lo-Res OFF)
}

void set_text(void) {
    POKE(0xC051, 0); // Text mode ON
}

void help(void) {
	set_text();
	printf("\n\n\n\nESC to exit\nJ / K to Rotate\nS to slice\n? for help\n");
	printf("Press any key to continue");
	cgetc();
}

int main(void)
{
	char c;
	int16_t lines=0, min_y=0, max_y=0;
	uint16_t line = 0;

	set_hgr();
	// TODO cleanup status line
	printf("\n\n\nESC to exit\n? for help");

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
		else if (c == 'S' || c == 's')
			slice(cube);
		else if (c == '?')
			help();
	}
	while (c != CH_ESC);

	return 0;
}
