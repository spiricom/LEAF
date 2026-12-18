/*==============================================================================
 
 leaf-math.h
 Created: 22 Jan 2017 7:02:56pm
 Author:  Michael R Mulshine
 
 ==============================================================================*/

#ifndef LEAF_MATH_H_INCLUDED
#define LEAF_MATH_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif
    
#include "leaf-global.h"
#include "math.h"
#include "stdint.h"
#include "stdlib.h"
#include "limits.h"
#include "leaf-tables.h"
    //==============================================================================
    
    //==============================================================================
    
    /*!
     @ingroup math
     @{
     */
    
    // Allows for bitwise operations on floats
    union unholy_t { /* a union between a float and an integer */
        float f;
        int i;
    };

#define SQRT8 2.82842712475f
#define LEAF_SQRT2 1.41421356237f
#define WSCALE 1.30612244898f
#define PI              (3.14159265358979f)
#define TWO_PI          (6.28318530717958f)
#define HALF_PI         (1.570796326794897f)
#define INV_TWO_PI		(0.159154943091895f)
#define INV_TWO_PI_TIMES_SINE_TABLE_SIZE		(325.949323452201648f)
#define VSF             1.0e-38f
    
#define INV_128         0.0078125f
    
#define INV_20         0.05f
#define INV_40         0.025f
#define INV_80         0.0125f
#define INV_160        0.00625f
#define INV_320        0.003125f
#define INV_640        0.0015625f
#define INV_1280       0.00078125f
#define INV_2560       0.000390625f
#define INV_5120       0.0001953125f
#define INV_10240      0.00009765625f
#define INV_20480      0.000048828125f
    
#define INV_44100      0.00002267573f
#define INV_48000      0.00002083333f
    
    
#define INV_TWELVE                 0.0833333333f
#define INV_440                     0.0022727273f
    
#define LOG2                             0.3010299957f
#define INV_LOG2                     3.321928095f
    
#define SOS_M                         343.0f
#define TWO_TO_5                     32.0f
#define INV_TWO_TO_5             0.03125f
#define TWO_TO_7                     128.f
#define INV_TWO_TO_7             0.0078125f
#define TWO_TO_8                     256.f
#define INV_TWO_TO_8             0.00390625f
#define TWO_TO_9                     512.f
#define INV_TWO_TO_9             0.001953125f
#define TWO_TO_10                 1024.f
#define INV_TWO_TO_10         0.0009765625f
#define TWO_TO_11                 2048.f
#define INV_TWO_TO_11         0.00048828125f
#define TWO_TO_12                 4096.f
#define INV_TWO_TO_12         0.00024414062f
#define TWO_TO_15                 32768.f
#define TWO_TO_16                 65536.f
#define INV_TWO_TO_15         0.00003051757f
#define INV_TWO_TO_16         0.00001525878f
#define TWO_TO_16_MINUS_ONE 65535.0f
#define TWO_TO_23        8388608.0f
#define INV_TWO_TO_23    0.00000011920929f
#define TWO_TO_31        2147483648.0f
#define INV_TWO_TO_31    0.000000000465661f
#define TWO_TO_32        4294967296.0f
#define TWO_TO_32_ONE_QUARTER        1073741824u
#define TWO_TO_32_THREE_QUARTERS        3221225472u
#define INV_TWO_TO_32    0.000000000232831f

#define TWO_TO_32_INT        4294967296u
#define TWO_TO_31_INT        2147483648u
    
//#define SQRT2  1.414213562373095f
#define INV_SQRT2  0.707106781186548f

#define LOGTEN 2.302585092994

#define log10f_fast(x)  (log2f_approx(x)*0.3010299956639812f)
#define twelfthRootOf2    1.0594630943592952646f

/*
#define bit_cast(T, ...) \
    (*(typeof(T)*) memcpy(&(T){0}, &(typeof(__VA_ARGS__)) {(__VA_ARGS__)}, sizeof(T)))
*/

#ifdef ITCMRAM
float __attribute__ ((section(".itcmram"))) __attribute__ ((aligned (32))) LEAF_clip(float min, float val, float max)
#else
    static inline float LEAF_clip(float min, float val, float max)
#endif
{

    if (val < min)
    {
        return min;
    }
    else if (val > max)
    {
        return max;
    }
    else
    {
        return val;
    }
}
////http://blog.harrylau.com/2008/05/static-inline-vs-extern-inline.html
/// added static in line to make compilers happy
static inline int   LEAF_clipInt(int min, int val, int max)
{
    int tempmin = min;
    int tempmax = max;
    if (min > max)
    {
        tempmin = max;
        tempmax = min;
    }
    if (val < tempmin) {
        return tempmin;
    } else if (val > tempmax) {
        return tempmax;
    } else {
        return val;
    }
}


// This is a fast approximation to log2() found on http://openaudio.blogspot.com/2017/02/faster-log10-and-pow.html credited to this post https://community.arm.com/developer/tools-software/tools/f/armds-forum/4292/cmsis-dsp-new-functionality-proposal/22621#22621
// Y = C[0]*F*F*F + C[1]*F*F + C[2]*F + C[3] + E;
static inline float log2f_approx(float X) {
    float Y, F;
    int E;
    F = frexpf(fabsf(X), &E);
    Y = 1.23149591368684f;
    Y *= F;
    Y += -4.11852516267426f;
    Y *= F;
    Y += 6.02197014179219f;
    Y *= F;
    Y += -3.13396450166353f;
    Y += E;
    return(Y);
}

//another log2Approximation
static inline float log2f_approx2(float x)
{
    return (0.1640425613334452f * x*x*x) + (-1.098865286222744f * x*x) + (3.148297929334117f * x) + -2.213475204444817f;
}

// Fast IEEE-754 log2 approximation (~3-4 CPU cycles)
static inline float fast_log2f(float x) {
    union { float f; uint32_t i; } vx = { x };
    union { uint32_t i; float f; } mx = { (vx.i & 0x007FFFFF) | 0x3f000000 };
    float y = (float)vx.i * 1.1920928955078125e-7f;
    return y - 124.22551499f - 1.498030302f * mx.f - 1.72587999f / (0.3520887068f + mx.f);
}

// Fast IEEE-754 exp2 approximation (~3-4 CPU cycles)
static inline float fast_exp2f(float p) {
    float offset = (p < 0.0f) ? 1.0f : 0.0f;
    float clipp = (p < -126.0f) ? -126.0f : p;
    int w = (int)clipp;
    float z = clipp - (float)w + offset;
    union { uint32_t i; float f; } v = {
        (uint32_t)((1 << 23) * (clipp + 121.2740575f + 27.7280233f / (4.84252568f - z) - 1.49012907f * z))
    };
    return v.f;
}

static inline float interpolate3max(float *buf, const int peakindex)
{
    float a = buf[peakindex-1];
    float b = buf[peakindex];
    float c = buf[peakindex+1];
    float realpeak;
    
    realpeak = b + (float)0.125 * (c - a) * (c - a) / ((float)2. * b - a - c);
    
    return(realpeak);
}

static inline float interpolate3phase(float *buf, const int peakindex)
{
    float a = buf[peakindex-1];
    float b = buf[peakindex];
    float c = buf[peakindex+1];
    float fraction;
    
    fraction = ((float)0.5 * (c - a)) / ((float)2. * b - a - c);
    
    return(fraction);
}

static inline float LEAF_map(float value, float istart, float istop, float ostart, float ostop)
{
    return ostart + (ostop - ostart) * ((value - istart) / (istop - istart));
}

static inline float LEAF_mapFromZeroToOneInput(float value, float ostart, float ostop)
{
    return ostart + (ostop - ostart) * value;
}

static inline float LEAF_mapToZeroToOneOutput(float value, float istart, float istop)
{
    return ((value - istart) / (istop - istart));
}

// from http://www.wild-magic.com - found on music-dsp list
static inline float fastcosf(float fAngle)
{
    float fASqr = fAngle*fAngle;
    float fResult = -2.605e-07f;
    fResult *= fASqr;
    fResult += 2.47609e-05f;
    fResult *= fASqr;
    fResult -= 1.3888397e-03f;
    fResult *= fASqr;
    fResult += 4.16666418e-02f;
    fResult *= fASqr;
    fResult -= 4.999999963e-01f;
    fResult *= fASqr;
    fResult += 1.0f;
    return fResult;
}

static inline float fastercosf(float fAngle)
{
    float fASqr = fAngle*fAngle;
    float fResult = 3.705e-02f;
    fResult *= fASqr;
    fResult -= 4.967e-01f;
    fResult *= fASqr;
    fResult += 1.0f;
    return fResult;
}

static inline float fasttanf (float fAngle)
{
    float fASqr = fAngle*fAngle;
    float fResult = 9.5168091e-03f;
    fResult *= fASqr;
    fResult += 2.900525e-03f;
    fResult *= fASqr;
    fResult += 2.45650893e-02f;
    fResult *= fASqr;
    fResult += 5.33740603e-02f;
    fResult *= fASqr;
    fResult += 1.333923995e-01f;
    fResult *= fASqr;
    fResult += 3.333314036e-01f;
    fResult *= fASqr;
    fResult += 1.0f;
    fResult *= fAngle;
    return fResult;
}

static inline float fastertanf(float fAngle)
{
    float fASqr = fAngle*fAngle;
    float fResult = 2.033e-01f;
    fResult *= fASqr;
    fResult += 3.1755e-01f;
    fResult *= fASqr;
    fResult += 1.0f;
    fResult *= fAngle;
    return fResult;
}
/* natural log on [0x1.f7a5ecp-127, 0x1.fffffep127]. Maximum relative error 9.4529e-5 */
static inline float my_faster_logf (float a)
{
    float m, r, s, t, i, f;
    int32_t e;
    union unholy_t unholy;
    unholy.f = a;
    e = (unholy.i - 0x3f2aaaab) & 0xff800000;
    union unholy_t unholy2;
    unholy2.i = (unholy.i - e);
    m = unholy2.f;
    i = (float)e * 1.19209290e-7f; // 0x1.0p-23
    /* m in [2/3, 4/3] */
    f = m - 1.0f;
    s = f * f;
    /* Compute log1p(f) for f in [-1/3, 1/3] */
    r = fmaf (0.230836749f, f, -0.279208571f); // 0x1.d8c0f0p-3, -0x1.1de8dap-2
    t = fmaf (0.331826031f, f, -0.498910338f); // 0x1.53ca34p-2, -0x1.fee25ap-2
    r = fmaf (r, s, t);
    r = fmaf (r, s, f);
    r = fmaf (i, 0.693147182f, r); // 0x1.62e430p-1 // log(2)
    return r;
}
// from Heng Li, a combination of inverse square root (see wiki) and inversion: https://bits.stephan-brumme.com/inverse.html
static inline float fastsqrtf(float x)
{
    union { float f; uint32_t i; } z = { x };
    z.i  = 0x5f3759df - (z.i >> 1);
    z.f *= (1.5f - (x * 0.5f * z.f * z.f));
    z.i = 0x7EEEEEEE - z.i;
    return z.f;
}

// alternative implementation for abs()
// REQUIRES: 32 bit integers
static inline int fastabs_int(int in){
    unsigned int r;
    int const mask = in >> 31;
    
    r = (in ^ mask) - mask;
    
    return (r);
}

// alternative implementation for abs()
// REQUIRES: 32 bit floats
 inline  static float fastabsf(float f)
{
    union
    {
        float f;
        unsigned int ui;
    }alias;
    
    alias.f = f;
    alias.ui &= 0x7fffffff;
    return alias.f;
}

static inline  double fastexp(double x) {
    x = 1.0 + (x * 0.0009765625);
    x *= x; x *= x; x *= x; x *= x;
    x *= x; x *= x; x *= x; x *= x;
    x *= x; x *= x;
    return x;
}

static inline float fastexpf(float x) {
    x = 1.0f + (x * 0.0009765625f);
    x *= x; x *= x; x *= x; x *= x;
    x *= x; x *= x; x *= x; x *= x;
    x *= x; x *= x;
    return x;
}

static inline  double fasterexp(double x) {
    x = 1.0 + (x * 0.00390625);
    x *= x; x *= x; x *= x; x *= x;
    x *= x; x *= x; x *= x; x *= x;
    return x;
}

static inline float fasterexpf(float x) {
    x = 1.0f + (x * 0.00390625f);
    x *= x; x *= x; x *= x; x *= x;
    x *= x; x *= x; x *= x; x *= x;
    return x;
}

static inline float fastExp3(float x)  // cubic spline approximation
{
    union { float f; int32_t i; } reinterpreter;

    reinterpreter.i = (int32_t)(12102203.0f*x) + 127*(1 << 23);
    int32_t m = (reinterpreter.i >> 7) & 0xFFFF;  // copy mantissa
    // empirical values for small maximum relative error (8.34e-5):
    reinterpreter.i +=
         ((((((((1277*m) >> 14) + 14825)*m) >> 14) - 79749)*m) >> 11) - 626;
    return reinterpreter.f;
}

static inline float fastExp4(float x)  // quartic spline approximation
{
    union { float f; int32_t i; } reinterpreter;

    reinterpreter.i = (int32_t)(12102203.0f*x) + 127*(1 << 23);
    int32_t m = (reinterpreter.i >> 7) & 0xFFFF;  // copy mantissa
    // empirical values for small maximum relative error (1.21e-5):
    reinterpreter.i += (((((((((((3537*m) >> 16)
        + 13668)*m) >> 18) + 15817)*m) >> 14) - 80470)*m) >> 11);
    return reinterpreter.f;
}

//not sure that this works
float fast_sinf2(float x);

// fast floating-point exp2 function taken from Robert Bristow Johnson's
// post in the music-dsp list on Date: Tue, 02 Sep 2014 16:50:11 -0400
static inline float fastexp2f(float x)
{
    if (x >= -127.0)
    {
        float accumulator, xPower;
        union {float f; int32_t i;} xBits;
        
        xBits.i = (int32_t)(x + 4096.0f) - 4096L;               /* integer part */
        x -= (float)(xBits.i);                                             /* fractional part */
        
        accumulator = 1.0f + 0.69303212081966f*x;
        xPower = x*x;
        accumulator += 0.24137976293709f*xPower;
        xPower *= x;
        accumulator += 0.05203236900844f*xPower;
        xPower *= x;
        accumulator += 0.01355574723481f*xPower;
        
        xBits.i += 127;                                                    /* bias integer part */
        xBits.i<<= 23;                                                     /* move biased int part into exponent bits */
        
        return accumulator * xBits.f;
    }
    else
    {
        return 0.0f;
    }
}


static inline float fastPowf(float a, float b) {
    union
    {
        float d; int x;
    }
    u = { a };

    u.x = (int)(b * (u.x - 1064866805) + 1064866805);
    return u.d;
}


//from Jesus Suarez in a comment on this article: https://martin.ankerl.com/2007/10/04/optimized-pow-approximation-for-java-and-c-c/
//based on this https://nic.schraudolph.org/pubs/Schraudolph99.pdf
static inline float fastPowfAlt(float a, float b) {
	union {
	float f;
	int i;
	} u = { a };
	u.i = (int)(b * (u.i - 1065307417) + 1065307417);
	return u.f;
}

//from this: https://gist.github.com/jrade/293a73f89dfef51da6522428c857802d
//untested - also should represent a and b as constants that leaf knows outside of the function.
/*
static inline float fastPowerOfTwo(float x)
{
    float a = (1 << 23);
    float b = (1 << 23) * 127;
    x = a * x + b;
    return bit_cast(float,((uint32_t)(x)));
}
*/

static inline double fastPow(double a, double b) {
    union {
        double d;
        int x[2];
    } u = { a };

    u.x[1] = (int)(b * (u.x[1] - 1072632447) + 1072632447);
    
    u.x[0] = 0;
    return u.d;
}



static inline int getBinCoeff(int N, int K)
{
   // This function gets the total number of unique combinations based upon N and K.
   // N is the total number of items.
   // K is the size of the group.
   // Total number of unique combinations = N! / ( K! (N - K)! ).
   // This function is less efficient, but is more likely to not overflow when N and K are large.
   // Taken from:  http://blog.plover.com/math/choose.html
   //
    int r = 1;
    int d;
   if (K > N) return 0;
   for (d = 1; d <= K; d++)
   {
      r *= N--;
      r /= d;
   }
   return r;
}

/*
 you pass in a float array to get back two indexes representing the volumes of the left (index 0) and right (index 1) channels
 when t is -1, volumes[0] = 0, volumes[1] = 1
 when t = 0, volumes[0] = 0.707, volumes[1] = 0.707 (equal-power cross fade)
 when t = 1, volumes[0] = 1, volumes[1] = 0
 */

static inline void LEAF_crossfade(float fade, float* volumes) {
    volumes[0] = sqrtf(0.5f * (1.0f + fade));
    volumes[1] = sqrtf(0.5f * (1.0f - fade));
}

// dope af
static inline float LEAF_chebyshevT(float in, uint32_t n){
    if (n == 0) return 1;
    else if (n == 1) return in;
    else return 2.0f * in * LEAF_chebyshevT(in, n-1) - LEAF_chebyshevT(in, n-2);
}


static inline void chebyFill(uint32_t tableSize, float* table, uint32_t numHarmonics, float* amps, uint32_t normalize, uint32_t zeroOffset, uint32_t centeredAtHalf)
{
	float invSize = (1.0f / (float)tableSize) * 2.0f;
    //get the value when input is zero, so we can offset the table to be centered at zero if desired

    float zeroValue = 0.0f;
    for (uint32_t j = 0; j < numHarmonics; j++)
    {
        zeroValue += LEAF_chebyshevT(0.0f, j+1) * amps[j];
    }
	for (uint32_t i = 0; i < tableSize; i++)
	{
		float value = 0.0f;
		for (uint32_t j = 0; j < numHarmonics; j++)
		{
			//value += (LEAF_chebyshevT((((float)i * invSize) - 1.0f), j+1) * amps[j]) - (zeroOffset ? zeroValue : 0.0f);
		    value += (LEAF_chebyshevT((((float)i * invSize) - 1.0f), j+1) * amps[j]);// - (zeroOffset ? zeroValue : 0.0f);

			if (zeroOffset) {
				if((j)%4==1)
				{
					value += amps[j];
				}
				if((j)%4==3)
				{
					value += -1.0f * amps[j];
				}
			}


		}
		table[i] = value;
	}
	if (normalize)
	{
		float max = 0.0f;
		for (uint32_t i = 0; i < tableSize; i++)
		{
			float absVal = fabs(table[i]);
			if ( absVal > max)
			{
				max = absVal;
			}

		}

		float invMax = 1.0f / max;

		for (uint32_t i = 0; i < tableSize; i++)
		{
			table[i] *= invMax;

		}
	}
}


#if !(_WIN32 || _WIN64)
static inline float LEAF_CompoundChebyshevT(float in, int n, float* amps){
    float T[n+1];
    T[0] = 1.0f;
    T[1] = in;
    for (int i = 2; i <= n; ++i)
        T[i] = 2*in*T[i-1] - T[i-2];
    float out = 0;
    float amp = 0;
    for (int i = 0; i < n; ++i){
        out += amps[i]*T[i+1];
        amp += amps[i];
    }
    return out / amp ;
}
#endif

static inline float LEAF_frequencyToMidi(float f)
{
    return (69.0f + 12.0f * log2f(f * INV_440));
}

// Jones shaper
static inline float LEAF_shaper(float input, float m_drive)
{
    float fx = input * 2.0f;    // prescale
    float w, c, xc, xc2, xc4;
    
    xc = LEAF_clip(-SQRT8, fx, SQRT8);
    xc2 = xc*xc;
    c = 0.5f*fx*(3.0f - (xc2));
    xc4 = xc2 * xc2;
    w = (1.0f - xc2*0.25f + xc4*0.015625f) * WSCALE;
    float shaperOut = w*(c+ 0.05f*xc2)*(m_drive + 0.75f);
    shaperOut *= 0.5f;    // post_scale
    return shaperOut;
}

// round input to nearest rnd
static inline float LEAF_round (float input, float rnd)
{
    rnd = fabsf(rnd);
    
    if (rnd <= 0.0000001f) return input;
    
    float scale = 1.f / rnd;
    
    return roundf(input * scale) * rnd;
}



static inline float LEAF_bitwise_xor(float input, uint32_t op)
{
    union unholy_t unholy;
    unholy.f = input;
    unholy.i = (unholy.i ^ op);
    
    return unholy.f;
}

static inline float LEAF_reedTable(float input, float offset, float slope)
{
    float output = offset + (slope * input);
    if ( output > 1.0f) output = 1.0f;
    if ( output < -1.0f) output = -1.0f;
    return output;
}

static inline float   LEAF_softClip(float val, float thresh)
{
    float x;
    
    if(val > thresh)
    {
        x = thresh / val;
        return (1.0f - x) * (1.0f - thresh) + thresh;
    }
    else if(val < -thresh)
    {
        x = -thresh / val;
        return -((1.0f - x) * (1.0f - thresh) + thresh);
    }
    else
    {
        return val;
    }
}



static inline int     LEAF_isPrime(uint64_t number )
{
    if ( number == 2 ) return 1;
    if ( number & 1 ) {
        for ( int i=3; i<(int)sqrt((double)number)+1; i+=2 )
            if ( (number % i) == 0 ) return 0;
        return 1; // prime
    }
    else return 0; // even
}

// Adapted from MusicDSP: http://www.musicdsp.org/showone.php?id=238
static inline float LEAF_tanh(float x)
{
    
    if( x < -3.0f )
        return -1.0f;
    else if( x > 3.0f )
        return 1.0f;
    else
        return x * ( 27.0f + x * x ) / ( 27.0f + 9.0f * x * x );
}



// Adapted from MusicDSP: http://www.musicdsp.org/showone.php?id=238
static inline float LEAF_tanhNoClip(float x)
{
        return x * ( 27.0f + x * x ) / ( 27.0f + 9.0f * x * x );
}

// https://math.stackexchange.com/questions/107292/rapid-approximation-of-tanhx
static inline float fast_tanh(float x){
  float x2 = x * x;
  float a = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
  float b = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f));
  return a / b;
}

static inline float fast_tanh2(float x)
{
    return x*(2027025.0f+270270.0f*x*x+6930.0f*x*x*x*x+36.0f*x*x*x*x*x*x)/(2027025.0f+945945.0f*x*x+51975.0f*x*x*x*x+630.0f*x*x*x*x*x*x+x*x*x*x*x*x*x*x);
}

static inline float fast_tanh3(float x)
{
    float exp2x = fastexpf(2.0f*x);
    return(exp2x - 1.0f) / (exp2x + 1.0f);
}

//from antto on KVR forum
static inline float   fast_tanh4 (float x)
{
    float xa = fabsf(x);
    float x2 = xa * xa;
    float x3 = xa * x2;
    float x4 = x2 * x2;
    float x7 = x3 * x4;
    float res = (1.0f - 1.0f / (1.0f + xa + x2 + 0.58576695f * x3 + 0.55442112f * x4 + 0.057481508f * x7));
    float   result = (x < 0) ? -res : res;

    return (result);
}

static inline float InvSqrt(float x)
{
    float xhalf = 0.5f*x;
    int i = *(int*)&x; // get bits for floating value
    i = 0x5f3759df - (i>>1); // gives initial guess y0
    x = *(float*)&i; // convert bits back to float
    x = x*(1.5f-xhalf*x*x); // Newton step, repeating increases accuracy
    return x;
}

//from raphx on this post : https://www.kvraudio.com/forum/viewtopic.php?t=332930&start=30
static inline float fast_tanh5(float x)
{
    float a = x + 0.16489087f * x*x*x + 0.00985468f * x*x*x*x*x;
    float den = InvSqrt(1.0f + a * a);
    return a * den;
}

static inline float leaf_softClip(float sample)
{
    if (sample < -1.0f)
    {
        sample = -1.0f;
    } else if (sample > 1.0f)
    {
        sample = 1.0f;
    }
    return (1.5f * (sample - (((sample * sample * sample))* 0.3333333f)));
}

//from Olli Niemitalo
//https://dsp.stackexchange.com/questions/46629/finding-polynomial-approximations-of-a-sine-wave
static inline float fastSine(float x)
{
    float term1 = x * 1.570034357f;
    float term2 = x * x * x * -0.6425216143f;
    float term3 = x * x * x * x * x * 0.07248725712f;
    return term1+term2+term3;
}


    //0.001 base gives a good curve that goes from 1 to near zero
    //1000 gives a good curve from -1.0 to 0.0
    void LEAF_generate_exp(float* buffer, float base, float start, float end, float offset, int size);
    void LEAF_generate_table_skew_non_sym(float* buffer, float start, float end, float center, int size);
    void LEAF_generate_sine(float* buffer, int size);

    void LEAF_generate_atodb(float* buffer, int size, float min, float max);
    void LEAF_generate_atodbPositiveClipped(float* buffer, float lowerThreshold, float range, int size);
    void LEAF_generate_dbtoa(float* buffer, int size, float minDb, float maxDb);
    void LEAF_generate_mtof(float* buffer, float startMIDI, float endMIDI, int size);
    void LEAF_generate_ftom(float* buffer, float startFreq, float endFreq, int size);
    


// http://www.martin-finke.de/blog/articles/audio-plugins-018-polyblep-oscillator/
// http://www.kvraudio.com/forum/viewtopic.php?t=375517
// t = phase, dt = inc, assuming 0-1 phase
// assumes discontinuity at 0, so offset inputs as needed
static inline float LEAF_poly_blep(float t, float dt)
{
    dt = fabsf(dt);
    if (dt >= 0.0f)
    {
        // 0 <= t < 1
        if (t < dt)
        {
            t /= dt;
            return t+t - t*t - 1.0f;
        }
        // -1 < t < 0
        else if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t*t + t+t + 1.0f;
        }
        // 0 otherwise
        else return 0.0f;
    }

//this version is from this discussion: https://dsp.stackexchange.com/questions/54790/polyblamp-anti-aliasing-in-c
//    dt = -1.0f*dt;
//    float y = 0.0f;
//    if (t < 2.0f * dt)
//    {
//        float x = t / dt;
//        float u = 2.0f - x;
//        u *= u;
//        u *= u;
//        y += u;
//        if (t < dt) {
//            float v = 1.0f - x;
//            v *= v;
//            v *= v;
//            y -= 4.0f * v;
//        }
//    }
//    else if (t > 1.0f - (2.0f * dt))
//    {
//        float x = (t - 1.0f) / dt;
//        float u = 2.0f - x;
//        u *= u;
//        u *= u;
//        y += u;
//        if (t > 1.0f - dt) {
//            float v = 1.0f - x;
//            v *= v;
//            v *= v;
//            y += 4.0f * v;
//        }
//    }
//    return y * 0.083333333333333f; // divide by 12
    return 0.0f;
}

//this is messed up right now, don't use -- JS
static inline float LEAF_poly_blepInt(uint32_t t, uint32_t dt)
{

    // 0 <= t < 1
    uint32_t maxInt32minusDt = 4294967295u-dt;
    if (t < dt) {
        float tF = (((float) t) / ((float) dt));
        return tF+tF - tF*tF - 1.0f;
    }
    // -1 < t < 0
    else if (t > maxInt32minusDt) {
        float tF = (((float)(t - maxInt32minusDt)) / (float)dt);
        return tF*tF + tF+tF + 1.0f;
    }
    // 0 otherwise
    else return 0.0f;
}

//this version is from this discussion: https://dsp.stackexchange.com/questions/54790/polyblamp-anti-aliasing-in-c
static inline float LEAF_poly_blamp(float t, float dt)
{

    float y = 0.0f;
    if ((0.0f <= t) && (t < (2.0f * dt)))
    {
        float x = (t / dt);
        float u = 2.0f - x;
        float u2 = u * u;
        u *= u2 * u2;
        y -= u;
        if (t < dt)
        {
            float v = 1.0f - x;
            float v2 = v * v;
            v *= v2 * v2;
            y += 4.0f * v;
        }
    }
    return (y * dt) * 0.066666666666667f; // divide by 15

}

//-----------------------------------------------------------------------------
// name: mtof()
// desc: midi to freq, from PD source
//-----------------------------------------------------------------------------
static inline float LEAF_midiToFrequency(float f)
{
    if( f <= -1500.0f ) return (0);
    else if( f > 1499.0f ) return (LEAF_midiToFrequency(1499.0f));
    else return ( powf(2.0f, (f - 69.0f) * 0.083333333333333f) * 440.0f );
}


// alpha, [0.0, 1.0]
static inline float LEAF_interpolate_hermite (float A, float B, float C, float D, float alpha)
{
    alpha = LEAF_clip(0.0f, alpha, 1.0f);
    
    float a = -A*0.5f + (3.0f*B)*0.5f - (3.0f*C)*0.5f + D*0.5f;
    float b = A - (5.0f*B)*0.5f + 2.0f*C - D * 0.5f;
    float c = -A*0.5f + C*0.5f;
    float d = B;
    
    return a*alpha*alpha*alpha + b*alpha*alpha + c*alpha + d;
}


// from http://www.musicdsp.org/archive.php?classid=5#93
//xx is alpha (fractional part of sample value)
//grabbed this from Tom Erbe's Delay pd code
static inline float LEAF_interpolate_hermite_x(float yy0, float yy1, float yy2, float yy3, float xx)
{
    // 4-point, 3rd-order Hermite (x-form)
    float c0 = yy1;
    float c1 = 0.5f * (yy2 - yy0);
    float y0my1 = yy0 - yy1;
    float c3 = (yy1 - yy2) + 0.5f * (yy3 - y0my1 - yy2);
    float c2 = y0my1 + c1 - c3;
    
    return ((c3 * xx + c2) * xx + c1) * xx + c0;
}

//this is a direct way of computing the thing. Another method is suggested in this paper:
//https://www.researchgate.net/publication/224312927_A_computationally_efficient_coefficient_update_technique_for_Lagrange_fractional_delay_filters
//but the advantages of that only happen above 3rd-order. For 3rd-order interpolation, the mults and adds would be the same.
static inline float LEAF_interpolate_lagrange(float y0, float y1, float y2, float y3, float d)
{
    //
    float dp1 = d+1.0f;
    float dm1 = d-1.0f;
    float dm2 = d-2.0f;

    float pdp1d = dp1*d;
    float pddm1 = d*dm1;
    float pdm1dm2 = dm1*dm2;

    float h0 = -0.166666666666667f * pddm1 * dm2;
    float h1 = 0.5f * dp1 * pdm1dm2;
    float h2 = -0.5f * pdp1d * dm2;
    float h3 = 0.166666666666667f * pdp1d * dm2;

    return ((h3*y3) + (h2*y2) + (h1*y1)+ (h0*y0));
}



// alpha, [0.0, 1.0]
static inline float LEAF_interpolation_linear (float A, float B, float alpha)
{
    alpha = LEAF_clip(0.0f, alpha, 1.0f);
    
    float omAlpha = 1.0f - alpha;
    
    // First 1/2 of interpolation
    float out = A * omAlpha;
    
    out += B * alpha;
    
    return out;
}



static inline float mtof(float f)
{
    if (f <= -1500.0f) return(0);
    else if (f > 1499.0f) return(mtof(1499.0f));
    else return (8.17579891564f * expf(0.0577622650f * f));
}

static inline float fast_mtof(float f)
{
    return (8.17579891564f * fastexpf(0.0577622650f * f));
}

static inline float faster_mtof(float f)
{
    return (8.17579891564f * fasterexpf(0.0577622650f * f));
}

static inline float ftom(float f)
{
    return (f > 0 ? 17.3123405046f * logf(.12231220585f * f) : -1500.0f);
}

static inline float powtodb(float f)
{
    if (f <= 0) return (0);
    else
    {
        float val = 100.0f + 10.0f/LOGTEN * logf(f);
        return (val < 0.0f ? 0.0f : val);
    }
}

static inline float rmstodb(float f)
{
    if (f <= 0) return (0);
    else
    {
        float val = 100 + 20.f/LOGTEN * log(f);
        return (val < 0 ? 0 : val);
    }
}

static inline float dbtopow(float f)
{
    if (f <= 0)
        return(0);
    else
    {
        if (f > 870.0f)
            f = 870.0f;
        return (expf((LOGTEN * 0.1f) * (f-100.0f)));
    }
}

static inline float dbtorms(float f)
{
    if (f <= 0)
        return(0);
    else
    {
        if (f > 485.0f)
            f = 485.0f;
    }
    return (expf((LOGTEN * 0.05f) * (f-100.0f)));
}




// built in compiler popcount functions should be faster but we want this to be portable
// could try to add some define that call the correct function depending on compiler
// or let the user pointer popcount() to whatever they want
// something to look into...
static inline int popcount(unsigned int x)
{
//    int c = 0;
//    for (; x != 0; x &= x - 1)
//        c++;
//    return c;
    unsigned long long y;
    y = x * 0x0002000400080010ULL;
    y = y & 0x1111111111111111ULL;
    y = y * 0x1111111111111111ULL;
    y = y >> 60;
    return (int) y;
}

static inline float median3f(float a, float b, float c)
{
    return fmax(fmin(a, b), fmin(fmax(a, b), c));
}


  
static inline float atodb(float a)
{
    return 20.0f*log10f(a);
}
static inline float fasteratodb(float a)
{
    return 20.0f*log10f_fast(a);
}

static inline float dbtoa(float db)
{
    return powf(10.0f, db * 0.05f);
}


static inline float fastdbtoa(float db)
{
    //return powf(10.0f, db * 0.05f);
    return expf(0.115129254649702f * db); //faster version from http://openaudio.blogspot.com/2017/02/faster-log10-and-pow.html
}

static inline float fasterdbtoa(float db)
{
    //return powf(10.0f, db * 0.05f);
    return fasterexpf(0.115129254649702f * db); //faster version from http://openaudio.blogspot.com/2017/02/faster-log10-and-pow.html
}


static inline float maximum (float num1, float num2)
{
    return (num1 > num2 ) ? num1 : num2;
}

static inline float minimum (float num1, float num2)
{
    return (num1 < num2 ) ? num1 : num2;
}
    //==============================================================================
#if LEAF_INCLUDE_MINBLEP_TABLES
#ifdef ITCMRAM
void __attribute__ ((section(".itcmram"))) __attribute__ ((aligned (32))) place_step_dd(float *buffer, int index, float phase, float w, float scale);
#else
void place_step_dd(float *buffer, int index, float phase, float w, float scale);
#endif
#ifdef ITCMRAM
void __attribute__ ((section(".itcmram"))) __attribute__ ((aligned (32))) place_slope_dd(float *buffer, int index, float phase, float w, float slope_delta);
#else
void place_slope_dd(float *buffer, int index, float phase, float w, float slope_delta);
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif  // LEAF_MATH_H_INCLUDED

//==============================================================================

