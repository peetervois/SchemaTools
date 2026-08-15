

#include "testmain.h"
#include <ctype.h>

size_t count_tests = 0;
size_t count_errors = 0;

int main( void )
{
    test_buf();
    test_flater();
    test_allitems();

    printf("\n\n");
    printf("Number of tests performed: %ld \n", count_tests );
    printf("   Number of tests failed: %ld \n", count_errors );
    printf("\n\n");
    return 0;
}

char details[20] = { 0 };

bool bincompare( uint8_t *b1, uint8_t *b2, size_t len )
{
    for( size_t i=0; i<len; i++ )
    {
        if( b1[i] != b2[i] )
        {
            snprintf( details, 20, " [%ld]", i );
            return false;
        }
    }
    return true;
}

bool hexcompare( uint8_t *b1, char *b2 )
{
    size_t i = 0;
    while( *b2 != 0 )
    {
        while( (*b2 != 0) && (isspace( (unsigned char)*b2 ) || (*b2 == ',')) ) { b2++; }
        if( *b2 == 0 ) { break; }
        if( !isxdigit( (unsigned char)b2[0] ) || !isxdigit( (unsigned char)b2[1] ) )
        {
            snprintf( details, 20, " invalid hex" );
            return false;
        }
        unsigned char high = (unsigned char)(isdigit( (unsigned char)b2[0] ) ? b2[0] - '0' : (tolower( (unsigned char)b2[0] ) - 'a' + 10));
        unsigned char low = (unsigned char)(isdigit( (unsigned char)b2[1] ) ? b2[1] - '0' : (tolower( (unsigned char)b2[1] ) - 'a' + 10));
        if( b1[i] != (uint8_t)((high << 4) | low) )
        {
            snprintf( details, 20, " [%ld]", i );
            return false;
        }
        i++;
        b2 += 2;
    }
    return true;
}


void test( bool cond, char *msg )
{
    count_tests += 1;
    if( !cond )
    {
        count_errors += 1;
        printf( "error: %s %s\n", msg, details );
    }
    details[0] = 0;
}

void printhex( char *prep, uint8_t *start, uint8_t *end )
{
    printf( "%s ", prep );

    while( start < end )
    {
        printf("%02hhx,", *(start++) );
    }
    printf("\n");
}
