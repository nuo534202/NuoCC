struct point {
    int x;
    int y;
};

/* NuoCC rejects brace elision for an array whose element is a struct. */
struct point pair[1] = { 1, 2 };

int main() {
    return(0);
}
