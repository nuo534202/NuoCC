/*
 * printchar() writes one byte of its int argument. The high half of the
 * byte range must reach the output unchanged.
 */
int main() {
    printchar(0x80);
    printchar(0xff);
    printchar('\n');
    return(0);
}
