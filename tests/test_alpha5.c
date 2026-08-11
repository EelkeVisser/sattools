#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "sgdp4h.h"

static void check_decode(const char *text, long expected)
{
  long satno=-1;

  assert(satno_decode(text,&satno)==0);
  assert(satno==expected);
}

static void check_encode(long satno, const char *expected)
{
  char text[6];

  assert(satno_encode(satno,text)==0);
  assert(strcmp(text,expected)==0);
}

static FILE *catalog(void)
{
  FILE *file=tmpfile();

  assert(file!=NULL);
  fputs("ISS (ZARYA)\n",file);
  fputs("1 25544U 98067A   24001.50000000  .00000000  00000-0  00000-0 0  9991\n",file);
  fputs("2 25544  51.6400 100.0000 0005000 200.0000 160.0000 15.50000000123456\n",file);
  fputs("ALPHA-5 TEST\n",file);
  fputs("1 A1234U 24001A   24002.25000000  .00000000  00000-0  00000-0 0    01\n",file);
  fputs("2 A1234  97.5000 120.0000 0010000 210.0000 150.0000 14.25000000    01\n",file);
  rewind(file);
  return file;
}

static void test_conversion(void)
{
  static const long round_trip[]={0,1,99999,100000,101234,179999,
				  180000,229999,230000,339999};
  char text[6];
  long satno;
  size_t i;

  check_decode("0",0);
  check_decode("25544",25544);
  check_decode("A0000",100000);
  check_decode("H9999",179999);
  check_decode("J0000",180000);
  check_decode("N9999",229999);
  check_decode("P0000",230000);
  check_decode("Z9999",339999);
  check_decode("a1234",101234);

  check_encode(0,"00000");
  check_encode(99999,"99999");
  check_encode(100000,"A0000");
  check_encode(101234,"A1234");
  check_encode(179999,"H9999");
  check_encode(180000,"J0000");
  check_encode(339999,"Z9999");

  assert(satno_decode("",&satno)!=0);
  assert(satno_decode("I0000",&satno)!=0);
  assert(satno_decode("O0000",&satno)!=0);
  assert(satno_decode("A123",&satno)!=0);
  assert(satno_decode("A12X4",&satno)!=0);
  assert(satno_decode("100000",&satno)!=0);
  assert(satno_encode(-1,text)!=0);
  assert(satno_encode(340000,text)!=0);

  for (i=0;i<sizeof(round_trip)/sizeof(round_trip[0]);i++) {
    assert(satno_encode(round_trip[i],text)==0);
    assert(satno_decode(text,&satno)==0);
    assert(satno==round_trip[i]);
  }
}

static void test_tle_reader(void)
{
  orbit_t orb;
  FILE *file=catalog();

  assert(read_twoline(file,0,&orb)==0);
  assert(orb.satno==25544);
  assert(strcmp(orb.desig,"98067A  ")==0);

  assert(read_twoline(file,0,&orb)==0);
  assert(orb.satno==101234);
  assert(strcmp(orb.desig,"24001A  ")==0);
  assert(read_twoline(file,0,&orb)!=0);
  fclose(file);

  file=catalog();
  assert(read_twoline(file,101234,&orb)==0);
  assert(orb.satno==101234);
  fclose(file);
}

static void test_mismatched_tle_ids(void)
{
  orbit_t orb;
  FILE *file=tmpfile();

  assert(file!=NULL);
  fputs("1 A1234U 24001A   24002.25000000  .00000000  00000-0  00000-0 0    01\n",file);
  fputs("2 A1235  97.5000 120.0000 0010000 210.0000 150.0000 14.25000000    01\n",file);
  rewind(file);
  assert(read_twoline(file,0,&orb)!=0);
  fclose(file);
}

int main(void)
{
  test_conversion();
  test_tle_reader();
  test_mismatched_tle_ids();
  puts("Alpha-5 tests passed");
  return 0;
}
