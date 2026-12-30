#!/bin/bash

# This generates a binary file with the cube example from the A2-3D1 documentation

echo -en "\x10"                          > CUBE#0680FB # Initialize the Apple II screen
echo -en "\x08\x00"                     >> CUBE#0680FB # Clear screen
echo -en "\x05\x00\x00\x00\x00\x00\x00" >> CUBE#0680FB # Location in space X, Y, Z
echo -en "\x00\x00\x00"                 >> CUBE#0680FB # Pitch, Bank, Heading 0x1b08
# Cube
echo -en "\x01\x00\xff\x00\xff\x00\x03" >> CUBE#0680FB # Line 1 start
echo -en "\x02\x00\x01\x00\xff\x00\x03" >> CUBE#0680FB # Line 1 continue
echo -en "\x02\x00\x01\x00\x01\x00\x03" >> CUBE#0680FB # Line 2 continue
echo -en "\x02\x00\xff\x00\x01\x00\x03" >> CUBE#0680FB # Line 3 continue
echo -en "\x02\x00\xff\x00\xff\x00\x03" >> CUBE#0680FB # Line 4 continue
echo -en "\x02\x00\xff\x00\xff\x00\x05" >> CUBE#0680FB # Line 5 continue
echo -en "\x02\x00\x01\x00\xff\x00\x05" >> CUBE#0680FB # Line 6 continue
echo -en "\x03\x00\x01\x00\xff\x00\x03" >> CUBE#0680FB # Line 7 ray
echo -en "\x02\x00\x01\x00\x01\x00\x05" >> CUBE#0680FB # Line 8 continue
echo -en "\x03\x00\x01\x00\x01\x00\x03" >> CUBE#0680FB # Line 9 ray
echo -en "\x02\x00\xff\x00\x01\x00\x05" >> CUBE#0680FB # Line 10 continue
echo -en "\x03\x00\xff\x00\x01\x00\x03" >> CUBE#0680FB # Line 11 ray
echo -en "\x02\x00\xff\x00\xff\x00\x05" >> CUBE#0680FB # Line 12 continue
# Edge line
echo -en "\x01\x00\x00\x00\x01\x00\x03" >> CUBE#0680FB # Line 13 start
echo -en "\x02\x00\x00\x80\x00\x00\x03" >> CUBE#0680FB # Line 13 continue
echo -en "\x79" >> CUBE#061B00                         # End of Array
