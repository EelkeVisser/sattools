/* > satutl.c
 *
 */


#include "sgdp4h.h"

#include <ctype.h>

static char *st_start(char *buf);
static long i_read(char *str, int start, int stop);
static double d_read(char *str, int start, int stop);

/* ====================================================================
   Convert a numeric or Alpha-5 satellite ID to its catalog number.
   Alpha-5 uses A-H, J-N and P-Z for catalog-number prefixes 10-33.
   ==================================================================== */

int satno_decode(const char *text, long *satno)
{
  static const char alpha5[] = "ABCDEFGHJKLMNPQRSTUVWXYZ";
  const char *prefix;
  size_t i, length;
  long value=0;
  int first;

  if (text==NULL || satno==NULL)
    return -1;

  length=strlen(text);
  if (length==0 || length>5)
    return -1;

  first=toupper((unsigned char) text[0]);
  if (isdigit((unsigned char) first)) {
    for (i=0;i<length;i++) {
      if (!isdigit((unsigned char) text[i]))
	return -1;
      value=10*value+(text[i]-'0');
    }
  } else {
    if (length!=5)
      return -1;
    prefix=strchr(alpha5,first);
    if (prefix==NULL)
      return -1;
    value=10+(prefix-alpha5);
    for (i=1;i<length;i++) {
      if (!isdigit((unsigned char) text[i]))
	return -1;
      value=10*value+(text[i]-'0');
    }
  }

  *satno=value;
  return 0;
}

/* ====================================================================
   Convert a catalog number to its five-character numeric or Alpha-5 ID.
   ==================================================================== */

int satno_encode(long satno, char text[6])
{
  static const char alpha5[] = "ABCDEFGHJKLMNPQRSTUVWXYZ";
  long prefix;

  if (text==NULL || satno<0 || satno>339999)
    return -1;

  if (satno<100000) {
    sprintf(text,"%05ld",satno);
  } else {
    prefix=satno/10000;
    text[0]=alpha5[prefix-10];
    sprintf(text+1,"%04ld",satno%10000);
  }

  return 0;
}

 /* ====================================================================
   Read a string from key board, remove CR/LF etc.
   ==================================================================== */

void read_kb(char *buf)
{
int ii;

    fgets(buf, ST_SIZE-1, stdin);

    /* Remove the CR/LF etc. */
    for(ii = 0; ii < ST_SIZE; ii++)
        {
        if(buf[ii] == '\r' || buf[ii] == '\n')
            {
            buf[ii] = '\0';
            break;
            }
        }
}

/* ====================================================================
   Read orbit parameters for "satno" in file "filename", return -1 if
   failed to find the corresponding data. Call with satno = 0 to get the
   next elements of whatever sort.
   ==================================================================== */

int read_twoline(FILE *fp, long search_satno, orbit_t *orb)
{
  static char line1[ST_SIZE];
  static char line2[ST_SIZE];
  char satid[6];
  char *st1, *st2;
  long line1_satno,line2_satno;
  double bm, bx;
  
  // Set defaults
  strcpy(orb->desig,"");

  for (;;) {
    do {
      if(fgets(line1, ST_SIZE-1, fp) == NULL)
	return -1;
      st1=st_start(line1);
    } while(st1[0]!='1' || st1[1]!=' ' || strlen(st1)<7);

    memcpy(satid,st1+2,5);
    satid[5]='\0';
    if (satno_decode(satid,&line1_satno)==0 &&
	(search_satno<=0 || line1_satno==search_satno))
      break;
  }

  if (fgets(line2, ST_SIZE-1, fp)==NULL)
    return -1;
  st2=st_start(line2);
  if (st2[0]!='2' || st2[1]!=' ' || strlen(st2)<7)
    return -1;
  memcpy(satid,st2+2,5);
  satid[5]='\0';
  if (satno_decode(satid,&line2_satno)!=0 || line2_satno!=line1_satno) {
    return -1;
  }
  orb->ep_year = (int)i_read(st1, 19, 20);

  if(orb->ep_year < 57) orb->ep_year += 2000;
  else orb->ep_year += 1900;
  
  orb->ep_day =       d_read(st1, 21, 32);
  
  orb->ndot2 = d_read(st1, 34, 43);
  bm = d_read(st1, 45, 50) * 1.0e-5;
  bx = d_read(st1, 51, 52);
  orb->nddot6 = bm * pow(10.0, bx);
  bm = d_read(st1, 54, 59) * 1.0e-5;
  bx = d_read(st1, 60, 61);
  orb->bstar = bm * pow(10.0, bx);

  orb->eqinc = RAD(d_read(st2,  9, 16));
  orb->ascn = RAD(d_read(st2, 18, 25));
  orb->ecc  =     d_read(st2, 27, 33) * 1.0e-7;
  orb->argp = RAD(d_read(st2, 35, 42));
  orb->mnan = RAD(d_read(st2, 44, 51));
  orb->rev  =     d_read(st2, 53, 63);
  orb->norb =     i_read(st2, 64, 68);
  
  orb->satno = (int) line1_satno;

  //  sscanf(st1+9,"%s",orb->desig);
  strncpy(orb->desig,st1+9,8);
  orb->desig[8]='\0';

  return 0;
}

/* ==================================================================
   Locate the first non-white space character, return location.
   ================================================================== */

static char *st_start(char *buf)
{
    if(buf == NULL) return buf;

    while(*buf != '\0' && isspace(*buf)) buf++;

return buf;
}

/* ==================================================================
   Mimick the FORTRAN formatted read (assumes array starts at 1), copy
   characters to buffer then convert.
   ================================================================== */

static long i_read(char *str, int start, int stop)
{
long itmp=0;
char *buf, *tmp;
int ii;

    start--;    /* 'C' arrays start at 0 */
    stop--;

    tmp = buf = (char *)vector(stop-start+2, sizeof(char));

    for(ii = start; ii <= stop; ii++)
        {
        *tmp++ = str[ii];   /* Copy the characters. */
        }
    *tmp = '\0';            /* NUL terminate */

    itmp = atol(buf);       /* Convert to long integer. */
    free(buf);

return itmp;
}

/* ==================================================================
   Mimick the FORTRAN formatted read (assumes array starts at 1), copy
   characters to buffer then convert.
   ================================================================== */

static double d_read(char *str, int start, int stop)
{
double dtmp=0;
char *buf, *tmp;
int ii;

    start--;
    stop--;

    tmp = buf = (char *)vector(stop-start+2, sizeof(char));

    for(ii = start; ii <= stop; ii++)
        {
        *tmp++ = str[ii];   /* Copy the characters. */
        }
    *tmp = '\0';            /* NUL terminate */

    dtmp = atof(buf);       /* Convert to long integer. */
    free(buf);

return dtmp;
}

/* ==================================================================
   Allocate and check an all-zero array of memory (storage vector).
   ================================================================== */

void *vector(size_t num, size_t size)
{
void *ptr;

    ptr = calloc(num, size);
    if(ptr == NULL)
        {
        fatal_error("vector: Allocation failed %u * %u", num, size);
        }

return ptr;
}

/* ==================================================================
   Print out orbital parameters.
   ================================================================== */

void print_orb(orbit_t *orb)
{
  char satid[6];

  if (satno_encode(orb->satno,satid)!=0)
    strcpy(satid,"?????");
  printf("# Satellite ID = %s\n",satid);
  printf("# Satellite designation = %s\n",orb->desig);
  printf("# Epoch year = %d day = %.8f\n", orb->ep_year, orb->ep_day);
  printf("# Eccentricity = %.7f\n", orb->ecc);
  printf("# Equatorial inclination = %.4f deg\n", DEG(orb->eqinc));
  printf("# Argument of perigee = %.4f deg\n", DEG(orb->argp));
  printf("# Mean anomaly = %.4f deg\n", DEG(orb->mnan));
  printf("# Right Ascension of Ascending Node = %.4f deg\n", DEG(orb->ascn));
  printf("# Mean Motion (number of rev/day) = %.8f\n", orb->rev);
  printf("# First derivative of mean motion = %e\n",orb->ndot2);
  printf("# Second derivative of mean motion = %e\n",orb->nddot6);
  printf("# BSTAR drag = %.4e\n", orb->bstar);
  printf("# Orbit number = %ld\n", orb->norb);
}

/* ====================================================================== */
