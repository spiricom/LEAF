//
//  leaf-distortion.c
//  LEAF
//
//  Created by Jeff Snyder, Matthew Wang, Michael Mulshine, and Joshua Becker
//  Copyright © 2019 Princeton University. All rights reserved.
//

#if _WIN32 || _WIN64

#include "..\Inc\leaf-distortion.h"
#include "..\Inc\leaf-tables.h"
#include "..\Inc\leaf-math.h"
#include "..\Inc\leaf-filters.h"
#else


#include "../Inc/leaf-distortion.h"
#include "../Inc/leaf-tables.h"
#include "../Inc/leaf-math.h"
#include "../Inc/leaf-filters.h"
#ifdef ARM_MATH_CM7
#include "arm_math.h"
#endif
#endif
struct tOversampler{
    tMempool* mempool;
    uint32_t maxRatio;
    uint8_t allowHighQuality;
    uint32_t ratio;
    uint32_t offset;
    float* pCoeffs;
    float* upState;
    float* downState;
    uint32_t numTaps;
    uint32_t phaseLength;
};
//============================================================================================================
// Sample-Rate reducer
//============================================================================================================

void tSampleReducer_create(tMempool** const mp, tSampleReducer** const sr)
{
    ALLOC_FROM_POOL(tSampleReducer, sr, mp);
}

void tSampleReducer_init(LEAF* const leaf, tSampleReducer* const s)
{

    s->invRatio = 1.0f;
    s->hold = 0.0f;
    s->count = 0;

}

void tSampleReducer_free (tSampleReducer** const sr)
{
    tSampleReducer* s = *sr;
    
    mpool_free((char*)s, s->mempool);
}

float tSampleReducer_tick(tSampleReducer* const s, float input)
{
    if (s->count > s->invRatio)
    {
        s->hold = input;
        s->count = 0;
    }
    
    s->count++;
    return s->hold;
}


void tSampleReducer_setRatio(tSampleReducer* const s, float ratio)
{
    if ((ratio <= 1.0f) && (ratio >= 0.0f))
        s->invRatio = 1.0f / ratio;
    
}

#if LEAF_INCLUDE_OVERSAMPLER_TABLES
//============================================================================================================
// Oversampler
//============================================================================================================
// Latency is equal to the phase length (numTaps / ratio)
void tOversampler_create(tMempool** const mp, tOversampler** const osr)
{
    ALLOC_FROM_POOL(tOversampler, osr, mp);
}

void tOversampler_init(LEAF* const leaf, tOversampler* const os, int maxRatio, int extraQuality)
{

    int offset = 0;
    if (extraQuality) offset = 6;
    if (maxRatio == 2 || maxRatio == 4  || maxRatio == 8 ||
        maxRatio == 16 || maxRatio == 32 || maxRatio == 64)
    {

        os->offset = offset;
        os->maxRatio = maxRatio;
        os->allowHighQuality = extraQuality;
        os->ratio = os->maxRatio;
        uint_fast16_t idx = (int)(log2f(os->ratio))-1+os->offset;
        os->numTaps = __leaf_tablesize_firNumTaps[idx];
        os->phaseLength = os->numTaps / os->ratio;
        os->pCoeffs = (float*) __leaf_tableref_firCoeffs[idx];
        os->upState = (float*) mpool_alloc(sizeof(float) * os->numTaps * 2, os->mempool);
        os->downState = (float*) mpool_alloc(sizeof(float) * os->numTaps * 2, os->mempool);
    
}
}

void tOversampler_free (tOversampler** const osr)
{
    tOversampler* os = *osr;
    
    mpool_free((char*)os->upState, os->mempool);
    mpool_free((char*)os->downState, os->mempool);
    mpool_free((char*)os, os->mempool);
}

float tOversampler_tick(tOversampler* const os, float input, float* oversample, float (*effectTick)(float))
{
    tOversampler_upsample(os, input, oversample);
    
    for (int i = 0; i < os->ratio; i++) {
        oversample[i] = effectTick(oversample[i]);
    }
    
    return tOversampler_downsample(os, oversample);
}

// From CMSIS DSP Library
#ifdef ITCMRAM
void __attribute__ ((section(".itcmram"))) __attribute__ ((aligned (32))) tOversampler_upsample(tOversampler* const osr, float input, float* output)
#else
void tOversampler_upsample(tOversampler* const os, float input, float* output)
#endif
{
    if (os->ratio == 1)
    {
        output[0] = input;
        return;
    }
    
    float *pState = os->upState;                 /* State pointer */
    float *pCoeffs = os->pCoeffs;               /* Coefficient pointer */
    float *pStateCur;
    float *ptr1;                               /* Temporary pointer for state buffer */
    float *ptr2;                               /* Temporary pointer for coefficient buffer */
    float sum0;                                /* Accumulators */
    uint_fast16_t i, tapCnt;                    /* Loop counters */
    uint_fast16_t phaseLen = os->phaseLength;            /* Length of each polyphase filter component */
    uint_fast16_t j;
    
    /* os->pState buffer contains previous frame (phaseLen - 1) samples */
    /* pStateCur points to the location where the new input data should be written */
    pStateCur = os->upState + (phaseLen - 1U);
    
    /* Copy new input sample into the state buffer */
    *pStateCur = input;
    
    /* Address modifier index of coefficient buffer */
    j = 1U;
    
    /* Loop over the Interpolation factor. */
    i = os->ratio;
    
    while (i > 0U)
    {
        /* Set accumulator to zero */
        sum0 = 0.0f;
        
        /* Initialize state pointer */
        ptr1 = pState;
        
        /* Initialize coefficient pointer */
        ptr2 = pCoeffs + (os->ratio - j);
        
        /* Loop over the polyPhase length.
         Repeat until we've computed numTaps-(4*os->L) coefficients. */
        
        /* Initialize tapCnt with number of samples */
        tapCnt = phaseLen;
        
        while (tapCnt > 0U)
        {
            /* Perform the multiply-accumulate */
            sum0 += *ptr1++ * *ptr2;
            
            /* Upsampling is done by stuffing L-1 zeros between each sample.
             * So instead of multiplying zeros with coefficients,
             * Increment the coefficient pointer by interpolation factor times. */
            ptr2 += os->ratio;
            
            /* Decrement loop counter */
            tapCnt--;
        }
        
        /* The result is in the accumulator, store in the destination buffer. */
        *output++ = sum0 * os->ratio;
        
        /* Increment the address modifier index of coefficient buffer */
        j++;
        
        /* Decrement the loop counter */
        i--;
    }
    
    /* Advance the state pointer by 1
     * to process the next group of interpolation factor number samples */
    pState = pState + 1;
    
    /* Processing is complete.
     Now copy the last phaseLen - 1 samples to the satrt of the state buffer.
     This prepares the state buffer for the next function call. */
    
    /* Points to the start of the state buffer */
    pStateCur = os->upState;
    
    /* Initialize tapCnt with number of samples */
    tapCnt = (phaseLen - 1U);
    
    /* Copy data */
    while (tapCnt > 0U)
    {
        *pStateCur++ = *pState++;
        
        /* Decrement loop counter */
        tapCnt--;
    }
}

// From CMSIS DSP Library
#ifdef ITCMRAM
float __attribute__ ((section(".itcmram"))) __attribute__ ((aligned (32))) tOversampler_downsample(tOversampler *const osr, float* input)
#else
float tOversampler_downsample(tOversampler* const os, float* input)
#endif
{
    if (os->ratio == 1) return input[0];
    
    float *pState = os->downState;                 /* State pointer */
    float *pCoeffs = os->pCoeffs;               /* Coefficient pointer */
    float *pStateCur;                          /* Points to the current sample of the state */
    float *px0;                                /* Temporary pointer for state buffer */
    float *pb;                                 /* Temporary pointer for coefficient buffer */
    float x0, c0;                              /* Temporary variables to hold state and coefficient values */
    float acc0;                                /* Accumulator */
    uint32_t numTaps = os->numTaps;                 /* Number of filter coefficients in the filter */
    uint32_t i, tapCnt;
    float output;
    
    /* os->pState buffer contains previous frame (numTaps - 1) samples */
    /* pStateCur points to the location where the new input data should be written */
    pStateCur = os->downState + (numTaps - 1U);
    
    /* Copy decimation factor number of new input samples into the state buffer */
    i = os->ratio;
    
    do
    {
        *pStateCur++ = *input++;
        
    } while (--i);
    
    /* Set accumulator to zero */
    acc0 = 0.0f;
    
    /* Initialize state pointer */
    px0 = pState;
    
    /* Initialize coeff pointer */
    pb = pCoeffs;
    
    /* Initialize tapCnt with number of taps */
    tapCnt = numTaps;
    
    while (tapCnt > 0U)
    {
        /* Read coefficients */
        c0 = *pb++;
        
        /* Fetch 1 state variable */
        x0 = *px0++;
        
        /* Perform the multiply-accumulate */
        acc0 += x0 * c0;
        
        /* Decrement loop counter */
        tapCnt--;
    }
    
    /* Advance the state pointer by the decimation factor
     * to process the next group of decimation factor number samples */
    pState = pState + os->ratio;
    
    /* The result is in the accumulator, store in the destination buffer. */
    output = acc0;
    
    /* Processing is complete.
     Now copy the last numTaps - 1 samples to the start of the state buffer.
     This prepares the state buffer for the next function call. */
    
    /* Points to the start of the state buffer */
    pStateCur = os->downState;
    
    /* Initialize tapCnt with number of taps */
    tapCnt = (numTaps - 1U);
    
    /* Copy data */
    while (tapCnt > 0U)
    {
        *pStateCur++ = *pState++;
        
        /* Decrement loop counter */
        tapCnt--;
    }
    
    return output;
}

void    tOversampler_setRatio       (tOversampler* const os, int ratio)
{
    if (ratio == os->ratio) return;
    if (ratio > os->maxRatio) ratio = os->maxRatio;
    if (ratio == 1) os->ratio = ratio;
    else if (ratio == 2 || ratio == 4  || ratio == 8 ||
        ratio == 16 || ratio == 32 || ratio == 64)
    {
        os->ratio = ratio;
        int idx = (int)(log2f(os->ratio))-1+os->offset;
        os->numTaps = __leaf_tablesize_firNumTaps[idx];
        os->phaseLength = os->numTaps / os->ratio;
        os->pCoeffs = (float*) __leaf_tableref_firCoeffs[idx];
    }
}

void    tOversampler_setQuality     (tOversampler* const os, int quality)
{
    if (!os->allowHighQuality) return;
    int offset = 0;
    if (quality > 0) offset = 6;
    os->offset = offset;
    
    if (os->ratio == 1) return;
    
    int idx = (int)(log2f(os->ratio))-1+os->offset;
    os->numTaps = __leaf_tablesize_firNumTaps[idx];
    os->phaseLength = os->numTaps / os->ratio;
    os->pCoeffs = (float*) __leaf_tableref_firCoeffs[idx];
}

int tOversampler_getLatency(tOversampler* const os)
{
    return os->phaseLength;
}
#endif // LEAF_INCLUDE_OVERSAMPLER_TABLES

//============================================================================================================
// SIMPLER WAVEFOLDER
//============================================================================================================

void tWavefolder_create(tMempool** const mp, tWavefolder** const wf)
{
    ALLOC_FROM_POOL(tWavefolder, wf, mp);
}

void tWavefolder_init(LEAF* const leaf, tWavefolder* const w, float ffAmount, float fbAmount, float foldDepth)
{

tHighpass_init(leaf,&w->dcBlock, 1.0f);
    w->FBsample = 0.0f;
    w->offset = 0.0f;
    w->gain = 1.0f;
    w->foldDepth = foldDepth;
    w->FBAmount = fbAmount;
    w->FFAmount = ffAmount;
    w->invFBAmount = 1.0f / (1.0f + fbAmount);

}

void tWavefolder_free (tWavefolder** const wf)
{
    tWavefolder* w = *wf;
    
    mpool_free((char*)w, w->mempool);
}

void tWavefolder_setFFAmount(tWavefolder* const w, float ffAmount)
{
    w->FFAmount = ffAmount;
}
void tWavefolder_setFBAmount(tWavefolder* const w, float fbAmount)
{
    w->FBAmount = fbAmount;
    
    w->invFBAmount = 1.0f / (1.0f + fbAmount);
}

void tWavefolder_setFoldDepth(tWavefolder* const w, float foldDepth)
{
    w->foldDepth = foldDepth;
}

void tWavefolder_setOffset(tWavefolder* const w, float offset)
{
    w->offset = offset;
}

void tWavefolder_setGain(tWavefolder* const w, float gain)
{
    w->gain = gain;
}

float tWavefolder_tick(tWavefolder* const w, float in)
{
    //float sample = in * w->offset + (w->gain * w->offset);
    float sample = in;
    float curFB = w->FBAmount;
    float curFF = w->FFAmount;

    //softclip approx for tanh saturation in original code
    float ffSample = sample;
    if (ffSample <= -1.0f)
    {
        ffSample = -1.0f;
    } else if (ffSample >= 1.0f)
    {
        ffSample = 1.0f;
    }
    ffSample = ffSample - ((ffSample * ffSample * ffSample)* 0.3333333f);
    ffSample *= 1.499999f;
    float ff = (curFF * ffSample) + ((1.0f - curFF) * sample);

    //softclip approx for tanh saturation in original code
    float fbSample = w->FBsample;
    if (fbSample <= -1.0f)
    {
        fbSample = -1.0f;
    } else if (fbSample >= 1.0f)
    {
        fbSample = 1.0f;
    }
    fbSample = fbSample - ((fbSample * fbSample * fbSample)* 0.3333333f);
    fbSample *= 1.499999f;
    float fb = curFB * fbSample;

    float tempVal = 0.0f;
#ifdef ARM_MATH_CM7
    tempVal =arm_sin_f32(TWO_PI * sample);
#else
    tempVal =sinf(TWO_PI * sample);
#endif
    w->FBsample = (ff + fb) - w->foldDepth * tempVal;
    sample = w->FBsample * w->invFBAmount;
    sample = tHighpass_tick(&w->dcBlock, sample);
    return sample;
}

//============================================================================================================
// WAVEFOLDER
//============================================================================================================


//from the paper: Virtual Analog Model of the Lockhart Wavefolder
//by Fabián Esqueda, Henri Pöntynen, Julian D. Parker and Stefan Bilbao

void tLockhartWavefolder_create(tMempool** const mp, tLockhartWavefolder** const wf)
{
    ALLOC_FROM_POOL(tLockhartWavefolder, wf, mp);
}

void tLockhartWavefolder_init(LEAF* const leaf, tLockhartWavefolder* const w)
{

w->Ln1 = 0.0;
    w->Fn1 = 0.0;
    w->xn1 = 0.0;
    
    w->RL = 7.5e3;
    w->R = 15e3;
    w->VT = 26e-3;
    w->Is = 10e-16;
    
    w->a = 2.0*w->RL/w->R;
    w->b = (w->R+2.0*w->RL)/(w->VT*w->R);
    w->d = (w->RL*w->Is)/w->VT;
    w->half_a = 0.5 * w->a;
    w->longthing = (0.5*w->VT/w->b);
    
    
    // Antialiasing error threshold
    w->AAthresh = 10e-10; //10

	w->LambertThresh = 10e-12; //12  //was 8


    w->w = 0.0f;
    w->expw = 0.0f;
    w->p = 0.0f;
    w->r = 0.0f;
    w->s= 0.0f;
    w->myerr = 0.0f;
    w->l = 0.0f;
    w->u = 0.0f;
    w->Ln = 0.0f;
	w->Fn = 0.0f;
    w->tempsDenom = 0.0f;
    w->tempErrDenom = 0.0f;
    w->tempOutDenom = 0.0f;



}

void tLockhartWavefolder_free (tLockhartWavefolder** const wf)
{
    tLockhartWavefolder* w = *wf;
    
    mpool_free((char*)w, w->mempool);
    w = NULL;
}



double tLockhartWavefolderLambert(tLockhartWavefolder* const mwf, double x, double ln)
{
    // Initial guess (use previous value)
	mwf->w = ln;
    
    // Haley's method (Sec. 4.2 of the paper)
    for(int i=0; i<6000; i+=1) { //1000
        
    	mwf->expw = exp(mwf->w);
    	
        if (isinf(mwf->expw) || isnan(mwf->expw))
        {
        	mwf->expw = 10e-5;

        }
        
    	mwf->p = mwf->w*mwf->expw - x;
    	
        if (isinf(mwf->p) || isnan(mwf->p))
        {
        	mwf->p = 10e-5;

        }
        
    	mwf->r = (mwf->w+1.0)*mwf->expw;
    	
        if (isinf(mwf->r) || isnan(mwf->r))
        {
        	mwf->r = 10e-5;

        }
        
    	mwf->tempsDenom = (2.0*(mwf->w+1.0));
    	
        if ((mwf->tempsDenom == 0.0) || isinf(mwf->tempsDenom) || isnan(mwf->tempsDenom))
        {
        	mwf->tempsDenom = 10e-5;
        }
        
        mwf->s = (mwf->w+2.0)/mwf->tempsDenom;
        
        if (isnan(mwf->s) || isinf(mwf->s))
        {
        	mwf->s = 10e-5;
        }
        
        mwf->tempErrDenom = (mwf->r-(mwf->p*mwf->s));
         
        if ((mwf->tempErrDenom == 0.0) || isinf(mwf->tempErrDenom) || isnan(mwf->tempErrDenom))
        {
        	mwf->tempErrDenom = 10e-5;
        }
        
        mwf->myerr = (mwf->p/mwf->tempErrDenom);
         
        if (isnan(mwf->myerr) || isinf(mwf->myerr))
        {
        	mwf->myerr = 10e-5;
        }
        

        if ((fabs(mwf->myerr))<mwf->LambertThresh) {

        	break;
        }

        mwf->w = mwf->w - mwf->myerr;

         /*
        if (isinf(mwf->w) || isnan(mwf->w))
        {
        	mwf->w = 10e-5;
        	LEAF_error();
        }
*/

    }
    return mwf->w;
}

float tLockhartWavefolder_tick(tLockhartWavefolder* const w, float in)
{
    float out = 0.0f;
    
    // Compute Antiderivative
    w->l = (in > 0.0) - (in < 0.0);
    double tempbin = w->b*in;
    if (tempbin > 600.0)
    {
        tempbin = 600.0;
    }
    else if (tempbin < -600.0)
    {
        tempbin = -600.0;
    }
    w->u = w->d*exp(w->l*tempbin);
    
    if ((w->u == 0.0) || isinf(w->u) || isnan(w->u))
    {
    	w->u = 10e-5;

    }
    

    w->Ln = tLockhartWavefolderLambert(w,w->u,w->Ln1);
    /*
    if ((w->Ln == 0.0) || isinf(w->Ln) || isnan(w->Ln))
	{
		w->Ln = 10e-5;
		LEAF_error();
	}
*/
    w->Fn = (w->longthing*(w->Ln*(w->Ln + 2.0))) - (w->half_a*in*in);
    /*
    if ((w->Fn == 0.0) || isinf(w->Fn) || isnan(w->Fn))
	{
		w->Fn = 10e-5;
		LEAF_error();
	}
	*/
    // Check for ill-conditioning

    if (fabs(in-w->xn1)<w->AAthresh)
    {
        
        // Compute Averaged Wavefolder Output
    	double xn = 0.5*(in+w->xn1);
        double tempbxn = xn * w->b;
        if (tempbxn > 600.0)
        {
            tempbxn = 600.0;
        }
        else if (tempbxn < -600.0)
        {
            tempbxn = -600.0;
        }
    	w->u = w->d*exp(w->l*tempbxn);
        
    	if ((w->u == 0.0) || isinf(w->u) || isnan(w->u))
        {
        	w->u = 10e-5;


        }
        
    	w->Ln = tLockhartWavefolderLambert(w,w->u,w->Ln1);
    	/*
        if ((w->Ln == 0.0) || isinf(w->Ln) || isnan(w->Ln))
    	{
    		w->Ln = 10e-5;
    		LEAF_error();
    	}
    	*/
        out = (float)((w->l*w->VT*w->Ln) - (w->a*xn));

    }
    else
    {

        // Apply AA Form
    	w->tempOutDenom = (in-w->xn1);
    	
    	if ((w->tempOutDenom == 0.0) || isinf(w->tempOutDenom))
    	{
    		w->tempOutDenom = 10e-5;
    	}
    	
        out = (float)((w->Fn-w->Fn1)/w->tempOutDenom);
        /*
        if (isinf(out) || isnan(out))
		{
        	out = 10e-5;
        	LEAF_error();
		}
		*/

    }

    // Update States
    w->Ln1 = w->Ln;
    w->Fn1 = w->Fn;
    w->xn1 = (double)in;
    
    return out;
}

//============================================================================================================
// CRUSHER
//============================================================================================================
#define SCALAR 5000.f
#define INV_SCALAR 0.0002f

void tCrusher_create(tMempool** const mp, tCrusher** const cr)
{
    ALLOC_FROM_POOL(tCrusher, cr, mp);
}

void tCrusher_init(LEAF* const leaf, tCrusher* const c)
{
    c->sr = leaf->sampleRate;
    c->invSrTo48kRatio = 48000.0f / c->sr;
    c->op = 4;
    c->mult = SCALAR;
    c->div = 1.0f / SCALAR;
    c->rnd = 0.25f;
    c->srr = 0.25f;
    tSampleReducer_init(leaf,&c->sReducer);
    c->gain = (c->div / SCALAR) * 0.7f + 0.3f;
}

void tCrusher_free (tCrusher** const cr)
{
    tCrusher* c = *cr;
    
    mpool_free((char*)c, c->mempool);
}

float tCrusher_tick (tCrusher* const c, float input)
{
    float sample = input;
    
    sample *= c->mult;
    
    sample = (int32_t) sample;
    
    sample *= c->div;
    
    sample = LEAF_bitwise_xor(sample, c->op << 23);
    
    sample = LEAF_clip(-1.f, sample, 1.f);
    
    sample = LEAF_round(sample, c->rnd);
    
    sample = tSampleReducer_tick(&c->sReducer, sample);
    
    return sample * c->gain;
    
}

void    tCrusher_setOperation (tCrusher* const c, float op)
{
    c->op = (uint32_t) (op * 8.0f);
}

// 0.0 - 1.0
void    tCrusher_setQuality (tCrusher* const c, float val)
{
    val = LEAF_clip(0.f, val, 1.0f - INV_SCALAR);
    c->mult = ((val + INV_SCALAR) * SCALAR);
    c->div = 1.0f / ((val + INV_SCALAR) * SCALAR);
    
    //c->gain = (c->div * INV_SCALAR) * 0.7f + 0.3f;
}

// what decimal to round to
void    tCrusher_setRound (tCrusher* const c, float rnd)
{
    c->rnd = rnd;
}

void    tCrusher_setSamplingRatio (tCrusher* const c, float ratio)
{
    c->srr = ratio;

    tSampleReducer_setRatio(&c->sReducer, ratio * c->invSrTo48kRatio);
}

void    tCrusher_setSampleRate (tCrusher* const c, float sr)
{
    c->sr = sr;
    c->invSrTo48kRatio = 48000.0f / c->sr;
    tSampleReducer_setRatio(&c->sReducer, c->srr * c->invSrTo48kRatio);
}


//============================================================================================================
// Tube Distortion - from AirWindows HardVacuum plugin. Thanks Chris for all your awesome plugins - you are a hero!
//============================================================================================================


void tTubeDistortion_create(tMempool** const mp, tTubeDistortion** const cr)
{
    ALLOC_FROM_POOL(tTubeDistortion, cr, mp);
}

void tTubeDistortion_init(LEAF* const leaf, tTubeDistortion* const c)
{

    c->gain = 1.0f;
    c->lastSample = 0.0f;
    c->multistage = 1.0f;
    c->warmth = 0.63661977f;
    c->invWarmth = 1.0f - c->warmth;
    c->aura = 3.1415926f;
    c->wet = 1.0f;

}

void tTubeDistortion_free (tTubeDistortion** const cr)
{
    tTubeDistortion* c = *cr;
    mpool_free((char*)c, c->mempool);
}

float tTubeDistortion_tick (tTubeDistortion* const c, float input)
{
    float inputSample = input;
	float drySample = inputSample;

	float skew = (inputSample - c->lastSample);
	c->lastSample = inputSample;
	//skew will be direction/angle
	float bridgerectifier = fabs(skew);
	if (bridgerectifier > 3.1415926f) bridgerectifier = 3.1415926f;
	//for skew we want it to go to zero effect again, so we use full range of the sine
	bridgerectifier = sinf(bridgerectifier); // TODO: JS - should make this an approx or lookup for better performance
	if (skew > 0.0f)
	{
	    skew = bridgerectifier*c->aura;
	}
	else
	{
		skew = -bridgerectifier*c->aura;
	}
	//skew is now sined and clamped and then re-amplified again
	skew *= inputSample;
	//cools off sparkliness and crossover distortion
	skew *= 1.557079633f;
	//crank up the gain on this so we can make it sing
	//We're doing all this here so skew isn't incremented by each stage

	float countdown = c->multistage;
    float drive = 1.0f;
	//begin the torture
    float positive = 0.0f;
    float negative = 0.0f;

	while (countdown > 0.0f)
		{
			if (countdown > 1.0f) drive = 1.557079633f;
			else drive = countdown * (1.0f+(0.557079633f*c->invWarmth));
			//full crank stages followed by the proportional one
			//whee. 1 at full warmth to 1.5570etc at no warmth
			positive = drive - c->warmth;
			negative = drive + c->warmth;
			//set up things so we can do repeated iterations, assuming that
			//wet is always going to be 0-1 as in the previous plug.
			bridgerectifier = fabsf(inputSample);
			bridgerectifier += skew;
			//apply it here so we don't overload
			if (bridgerectifier > 1.57079633f) bridgerectifier = 1.57079633f;
			bridgerectifier = sinf(bridgerectifier);
			//the distortion section.
			bridgerectifier *= drive;
			bridgerectifier += skew;
			//again
			if (bridgerectifier > 1.57079633f) bridgerectifier = 1.57079633f;
			bridgerectifier = sinf(bridgerectifier);
			if (inputSample > 0)
				{
				inputSample = (inputSample*(1-positive+skew))+(bridgerectifier*(positive+skew));
				}
			else
				{
				inputSample = (inputSample*(1-negative+skew))-(bridgerectifier*(negative+skew));
				}
			//blend according to positive and negative controls
			countdown -= 1.0f;
			//step down a notch and repeat.
		}


		inputSample *= c->gain;


	if (c->wet !=1.0f) {
		inputSample = (inputSample * c->wet) + (drySample * (1.0f-c->wet));
	}

	return inputSample;
}

void tTubeDistortion_setGain(tTubeDistortion* const c, float gain)
{
    c->gain = gain;
}
void tTubeDistortion_setMultistage(tTubeDistortion* const c, float multistage)
{
    if (multistage > 1.0f) multistage *= multistage;
    c->multistage = multistage;
}

void tTubeDistortion_setWarmth(tTubeDistortion* const c, float warmth)
{
    c->invWarmth = 1.0f - warmth;
    c->warmth *= 0.63661977f;
}

void tTubeDistortion_setAura(tTubeDistortion* const c, float aura)
{
    c->aura = aura * 3.1415926f;
}

void tTubeDistortion_setWet(tTubeDistortion* const c, float wet)
{
    c->wet = wet;
    c->dry = 1.0f - wet;
}



//============================================================================================================
// Tube Distortion2 - from AirWindows Tube2 plugin. Thanks Chris for all your awesome plugins - you are a hero!
//============================================================================================================


void tTubeDistortion2_create(tMempool** const mp, tTubeDistortion2** const cr)
{
    ALLOC_FROM_POOL(tTubeDistortion2, cr, mp);
}

void tTubeDistortion2_init(LEAF* const leaf, tTubeDistortion2* const c)
{

    c->inputPad = 1.0f;
    c->previousSampleA = 0.0f;
    c->previousSampleB = 0.0f;
    c->previousSampleC = 0.0f;
    c->wet = 1.0f;
    c->dry = 0.0f;
    c->outputGain = 1.0f;
    c->overallScale = 0.00002268f;
    c->overallScale *= leaf->sampleRate;

}

void tTubeDistortion2_free (tTubeDistortion2** const cr)
{
    tTubeDistortion2* c = *cr;
    mpool_free((char*)c, c->mempool);
}

float tTubeDistortion2_tick (tTubeDistortion2* const c, float input)
{
    float inputSample = input;
	float drySample = inputSample;
		if (c->inputPad < 1.0f) inputSample *= c->inputPad;

		if (c->overallScale > 1.9f) {
			float stored = inputSample;
			inputSample += c->previousSampleA;
		    c->previousSampleA = stored;
		    inputSample *= 0.5f;
		} //for high sample rates on this plugin we are going to do a simple average

		if (inputSample > 1.0f) inputSample = 1.0f;
		if (inputSample < -1.0f) inputSample = -1.0f;

		//flatten bottom, point top of sine waveshaper
		inputSample *= c->invAsymPad;
		float sharpen = -inputSample;
		if (sharpen > 0.0f) sharpen = 1.0f+sqrtf(sharpen);
		else sharpen = 1.0f-sqrtf(-sharpen);
		inputSample -= inputSample*fabsf(inputSample)*sharpen*0.25f;
		//this will take input from exactly -1.0 to 1.0 max
		inputSample *= c->asymPad;
		//and we are asym clipping more when Tube is cranked, to compensate

		//original Tube algorithm: powerfactor widens the more linear region of the wave
		float factor = inputSample;
		for (int x = 0; x < c->powerFactor; x++) factor *= inputSample;
		if ((c->powerFactor % 2 == 1) && (inputSample != 0.0f)) factor = (factor/inputSample)*fabsf(inputSample);
		factor *= c->gainscaling;
		inputSample -= factor;
		inputSample *= c->outputscaling;

		if (c->overallScale > 1.9f) {
			float stored = inputSample;
			inputSample += c->previousSampleB;
		    c->previousSampleB = stored;
		    inputSample *= 0.5f;
		} //for high sample rates on this plugin we are going to do a simple average
		//end original Tube. Now we have a boosted fat sound peaking at 0dB exactly

		//hysteresis and spiky fuzz
		double slew = c->previousSampleC - inputSample;
		if (c->overallScale > 1.9f) {
			float stored = inputSample;
			inputSample += c->previousSampleC;
		    c->previousSampleC = stored;
		    inputSample *= 0.5f;
		} else c->previousSampleC = inputSample; //for this, need previousSampleC always
		if (slew > 0.0f) slew = 1.0f+(sqrt(slew)*0.5f);
		else slew = 1.0f-(sqrt(-slew)*0.5f);
		inputSample -= inputSample*fabsf(inputSample)*slew*c->gainscaling;
		//reusing gainscaling that's part of another algorithm
		if (inputSample > 0.52f) inputSample = 0.52f;
		if (inputSample < -0.52f) inputSample = -0.52f;
		inputSample *= 1.923076923076923f;
		//end hysteresis and spiky fuzz section

	return inputSample * c->outputGain;
}

void tTubeDistortion2_setOutputGain(tTubeDistortion2* const c, float gain)
{
    c->outputGain = gain;
}

void tTubeDistortion2_setInputGain(tTubeDistortion2* const c, float gain)
{
    c->inputPad = gain;
}

void tTubeDistortion2_setTube(tTubeDistortion2* const c, float tube)
{
    c->iterations = 1.0f - tube;
	    c->powerFactor = (9.0f*c->iterations)+1;
	    float powerfactor = (float)c->powerFactor;
	    c->asymPad = powerfactor;
        c->invAsymPad = 1.0f/c->asymPad;
	    c->gainscaling = 1.0f/(powerfactor+1.0f);
	    c->outputscaling = 1.0f + (1.0f/(powerfactor));
}

void tTubeDistortion2_setWet(tTubeDistortion2* const c, float wet)
{
    c->wet = wet;
    c->dry = 1.0f - wet;
}

void tTubeDistortion2_setSampleRate(tTubeDistortion2* const c, float sr)
{
    c->overallScale = 0.00002268f;
    c->overallScale *= sr;
}

//============================================================================================================
// MackieEQ - from AirWindows MackEQ plugin. Thanks Chris for all your awesome plugins - you are a hero!
//============================================================================================================


void tMackieEQ_create(tMempool** const mp, tMackieEQ** const cr)
{
    ALLOC_FROM_POOL(tMackieEQ, cr, mp);
}

void tMackieEQ_init(LEAF* const leaf, tMackieEQ* const c)
{
    c->iirSampleA = 0.0f;
    c->iirSampleB = 0.0f;
    c->iirSampleC = 0.0f;
    c->iirSampleD = 0.0f;
    c->iirSampleE = 0.0f;
    c->iirSampleF = 0.0f;
    for (int x = 0; x < 11; x++)
    {
        c->biquadA[x] = 0.0f; c->biquadB[x] = 0.0f; c->biquadC[x] = 0.0f; c->biquadD[x] = 0.0f;
    }

    c->outputGain = 1.0f;
    c->overallScale = 0.00002268f;
    c->overallScale *= leaf->sampleRate;
    c->inTrim = 1.0f;


    c->iirAmountA = 0.001860867f/c->overallScale;
    c->iirAmountB = 0.000287496f/c->overallScale;
    c->iirBassMid = 0.159f/c->overallScale;
    c->iirMidHigh = 0.236f/c->overallScale;

    c->biquadD[0] = c->biquadC[0] = c->biquadB[0] = c->biquadA[0] = 19160.0f / leaf->sampleRate;
    c->biquadA[1] = 0.431684981684982f;
    c->biquadB[1] = 1.1582298f;
    c->biquadC[1] = 0.657027382751269f;
    c->biquadD[1] = 1.076210852946577f;

    float K = tanf(M_PI * c->biquadA[0]); //lowpass
    float norm = 1.0f / (1.0f + K / c->biquadA[1] + K * K);
    c->biquadA[2] = K * K * norm;
    c->biquadA[3] = 2.0f * c->biquadA[2];
    c->biquadA[4] = c->biquadA[2];
    c->biquadA[5] = 2.0f * (K * K - 1.0f) * norm;
    c->biquadA[6] = (1.0f - K / c->biquadA[1] + K * K) * norm;

    K = tanf(M_PI * c->biquadB[0]);
    norm = 1.0f / (1.0f + K / c->biquadB[1] + K * K);
    c->biquadB[2] = K * K * norm;
    c->biquadB[3] = 2.0f * c->biquadB[2];
    c->biquadB[4] = c->biquadB[2];
    c->biquadB[5] = 2.0f * (K * K - 1.0) * norm;
    c->biquadB[6] = (1.0f - K / c->biquadB[1] + K * K) * norm;

    K = tanf(M_PI * c->biquadC[0]);
    norm = 1.0f / (1.0f + K / c->biquadC[1] + K * K);
    c->biquadC[2] = K * K * norm;
    c->biquadC[3] = 2.0f * c->biquadC[2];
    c->biquadC[4] = c->biquadC[2];
    c->biquadC[5] = 2.0f * (K * K - 1.0f) * norm;
    c->biquadC[6] = (1.0f - K / c->biquadC[1] + K * K) * norm;

    K = tanf(M_PI * c->biquadD[0]);
    norm = 1.0f / (1.0f + K / c->biquadD[1] + K * K);
    c->biquadD[2] = K * K * norm;
    c->biquadD[3] = 2.0f * c->biquadD[2];
    c->biquadD[4] = c->biquadD[2];
    c->biquadD[5] = 2.0f * (K * K - 1.0f) * norm;
    c->biquadD[6] = (1.0f - K / c->biquadD[1] + K * K) * norm;
    c->fpd = 1.0f; while (c->fpd < 16386.0f) c->fpd =rand()*UINT32_MAX;
}

void tMackieEQ_free (tMackieEQ** const cr)
{
    tMackieEQ* c = *cr;
    mpool_free((char*)c, c->mempool);
}

float tMackieEQ_tick (tMackieEQ* const c, float input)
{
    float inputSample = input;

    //if (fabsf(inputSample)<1.18e-23f) inputSample = c->fpd * 1.18e-17f; //anti denorms?

    if (fabsf(c->iirSampleA)<1.18e-37f) c->iirSampleA = 0.0f;
		c->iirSampleA = (c->iirSampleA * (1.0f - c->iirAmountA)) + (inputSample * c->iirAmountA);
		inputSample -= c->iirSampleA;

		if (c->inTrim != 1.0f) inputSample *= c->inTrim;

		//begin Mackity input stage
		float outSample = c->biquadA[2]*inputSample+c->biquadA[3]*c->biquadA[7]+c->biquadA[4]*c->biquadA[8]-c->biquadA[5]*c->biquadA[9]-c->biquadA[6]*c->biquadA[10];
		c->biquadA[8] = c->biquadA[7]; c->biquadA[7] = inputSample; inputSample = outSample; c->biquadA[10] = c->biquadA[9]; c->biquadA[9] = inputSample; //DF1

		if (inputSample > 1.0f) inputSample = 1.0f;
		if (inputSample < -1.0f) inputSample = -1.0f;
		inputSample -= powf(inputSample,5.0f)*0.1768f;

		outSample = c->biquadB[2]*inputSample+c->biquadB[3]*c->biquadB[7]+c->biquadB[4]*c->biquadB[8]-c->biquadB[5]*c->biquadB[9]-c->biquadB[6]*c->biquadB[10];
		c->biquadB[8] = c->biquadB[7]; c->biquadB[7] = inputSample; inputSample = outSample; c->biquadB[10] = c->biquadB[9]; c->biquadB[9] = inputSample; //DF1

		if (fabsf(c->iirSampleB)<1.18e-37f) c->iirSampleB = 0.0f;
		c->iirSampleB = (c->iirSampleB * (1.0f - c->iirAmountB)) + (inputSample * c->iirAmountB);
		inputSample -= c->iirSampleB;
		//end Mackity input stage

		//begin EQ section
		if (fabsf(c->iirSampleC)<1.18e-37f) c->iirSampleC = 0.0f;
		c->iirSampleC = (c->iirSampleC * (1.0f - c->iirBassMid)) + (inputSample * c->iirBassMid);

		float bassSample = c->iirSampleC;
		float midSample = inputSample - bassSample;

		if (c->gainBass != 1.0f) bassSample *= c->gainBass;
		if (bassSample > 1.0f) bassSample = 1.0f;
		if (bassSample < -1.0f) bassSample = -1.0f;
		bassSample -= (bassSample*bassSample*bassSample*bassSample*bassSample)*0.1768f;

		if (fabsf(c->iirSampleD)<1.18e-37f) c->iirSampleD = 0.0f;
		c->iirSampleD = (c->iirSampleD * (1.0f - c->iirBassMid)) + (bassSample * c->iirBassMid);
		bassSample = c->iirSampleD;
		//we've taken the bass sample, made the mids from it, distorted it
		//and hit it with another pole of darkening.
		//mid sample is still normal from undistorted bass

		if (fabsf(c->iirSampleE)<1.18e-37f) c->iirSampleE = 0.0f;
		c->iirSampleE = (c->iirSampleE * (1.0f - c->iirMidHigh)) + (midSample * c->iirMidHigh);
		float highSample = midSample - c->iirSampleE;
		midSample = c->iirSampleE;
		//here is where we make the high sample out of the mid, and take highs
		//away from the mid.

		if (fabsf(c->iirSampleF)<1.18e-37f) c->iirSampleF = 0.0f;
		c->iirSampleF = (c->iirSampleF * (1.0f - c->iirMidHigh)) + (highSample * c->iirMidHigh);
		highSample -= c->iirSampleF;

		if (c->gainHigh != 1.0f) highSample *= c->gainHigh;
		if (highSample > 1.0f) highSample = 1.0f;
		if (highSample < -1.0f) highSample = -1.0f;
		highSample -= (highSample*highSample*highSample*highSample*highSample)*0.1768f;
		//highpassing HighSample another stage, before distorting it

		inputSample = ((bassSample*c->outBass) + midSample + (highSample*c->outHigh))*4.0f;
		//end EQ section

		outSample = c->biquadC[2]*inputSample+c->biquadC[3]*c->biquadC[7]+c->biquadC[4]*c->biquadC[8]-c->biquadC[5]*c->biquadC[9]-c->biquadC[6]*c->biquadC[10];
		c->biquadC[8] = c->biquadC[7]; c->biquadC[7] = inputSample; inputSample = outSample; c->biquadC[10] = c->biquadC[9]; c->biquadC[9] = inputSample; //DF1

		if (inputSample > 1.0f) inputSample = 1.0f;
		if (inputSample < -1.0f) inputSample = -1.0f;
		inputSample -= (inputSample*inputSample*inputSample*inputSample*inputSample)*0.1768f;

		outSample = c->biquadD[2]*inputSample+c->biquadD[3]*c->biquadD[7]+c->biquadD[4]*c->biquadD[8]-c->biquadD[5]*c->biquadD[9]-c->biquadD[6]*c->biquadD[10];
		c->biquadD[8] = c->biquadD[7]; c->biquadD[7] = inputSample; inputSample = outSample; c->biquadD[10] = c->biquadD[9]; c->biquadD[9] = inputSample; //DF1

	return outSample * c->outputGain;
}

void tMackieEQ_setOutputGain(tMackieEQ* const c, float gain)
{
    c->outputGain = gain;
}

void tMackieEQ_setInputGain(tMackieEQ* const c, float gain)
{
    c->inTrim = gain * 10.0f;
    c->inTrim *= c->inTrim;
}

void tMackieEQ_setHigh(tMackieEQ* const c, float high)
{
    c->gainHigh = high * high * 4.0f;
    c->outHigh = sqrtf(high);
}

void tMackieEQ_setLow(tMackieEQ* const c, float low)
{
    c->gainBass = low * low * 4.0f;
    c->outBass = sqrtf(low);
}


void tMackieEQ_setSampleRate(tMackieEQ* const c, float sr)
{
    c->overallScale = 0.00002268f;
    c->overallScale *= sr;

    c->iirAmountA = 0.001860867f/c->overallScale;
    c->iirAmountB = 0.000287496f/c->overallScale;
    c->iirBassMid = 0.159f/c->overallScale;
    c->iirMidHigh = 0.236f/c->overallScale;

    c->biquadD[0] = c->biquadC[0] = c->biquadB[0] = c->biquadA[0] = 19160.0f / sr;
    c->biquadA[1] = 0.431684981684982f;
    c->biquadB[1] = 1.1582298f;
    c->biquadC[1] = 0.657027382751269f;
    c->biquadD[1] = 1.076210852946577f;

    float K = tanf(M_PI * c->biquadA[0]); //lowpass
    float norm = 1.0f / (1.0f + K / c->biquadA[1] + K * K);
    c->biquadA[2] = K * K * norm;
    c->biquadA[3] = 2.0f * c->biquadA[2];
    c->biquadA[4] = c->biquadA[2];
    c->biquadA[5] = 2.0f * (K * K - 1.0f) * norm;
    c->biquadA[6] = (1.0f - K / c->biquadA[1] + K * K) * norm;

    K = tanf(M_PI * c->biquadB[0]);
    norm = 1.0f / (1.0f + K / c->biquadB[1] + K * K);
    c->biquadB[2] = K * K * norm;
    c->biquadB[3] = 2.0f * c->biquadB[2];
    c->biquadB[4] = c->biquadB[2];
    c->biquadB[5] = 2.0f * (K * K - 1.0) * norm;
    c->biquadB[6] = (1.0f - K / c->biquadB[1] + K * K) * norm;

    K = tanf(M_PI * c->biquadC[0]);
    norm = 1.0f / (1.0f + K / c->biquadC[1] + K * K);
    c->biquadC[2] = K * K * norm;
    c->biquadC[3] = 2.0f * c->biquadC[2];
    c->biquadC[4] = c->biquadC[2];
    c->biquadC[5] = 2.0f * (K * K - 1.0f) * norm;
    c->biquadC[6] = (1.0f - K / c->biquadC[1] + K * K) * norm;

    K = tanf(M_PI * c->biquadD[0]);
    norm = 1.0f / (1.0f + K / c->biquadD[1] + K * K);
    c->biquadD[2] = K * K * norm;
    c->biquadD[3] = 2.0f * c->biquadD[2];
    c->biquadD[4] = c->biquadD[2];
    c->biquadD[5] = 2.0f * (K * K - 1.0f) * norm;
    c->biquadD[6] = (1.0f - K / c->biquadD[1] + K * K) * norm;
}