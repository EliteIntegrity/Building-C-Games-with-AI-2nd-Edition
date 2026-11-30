// Not built. Planted for the check of sizes, which finds no fault in
// it: ten lines, as many as the planted faults are allowed, none of
// them too long. The next two lines are 80 characters each, though in
// the second, two characters take more than one byte of UTF-8.
// 80 characters: --------------------------------------------------------------
// 80 characters, with − and ²: ------------------------------------------------
// Square brackets and semicolons, which CMake's lists treat specially:
int pair[2] = {1, 2}; int open[3
    ]; // This line ends in a backslash, as a long macro's lines do, \
// so that the two lines would be one too long if they were joined.
