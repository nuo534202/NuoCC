int main(void)
{
  int count; char byte_value;  /* NuoCC's char is unsigned. */

  byte_value= 20; print byte_value;
  count= 10; print count;

  for (count= 1; count <= 5; count= count + 1) { print count; }
  for (count= 253; count <= 257; count= count + 1) {
    byte_value= (char)count; print byte_value;
  }
    return(0);
}
