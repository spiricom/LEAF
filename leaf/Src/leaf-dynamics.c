/*==============================================================================

    leaf-dynamics.c
    Created: 30 Nov 2018 11:56:49am
    Author:  airship

==============================================================================*/

#if _WIN32 || _WIN64

#include "..\Inc\leaf-dynamics.h"

#else

#include "../Inc/leaf-dynamics.h"

#endif

//==============================================================================

// ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ Compressor ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ //

/*
 tCompressor*    tCompressorInit(int tauAttack, int tauRelease)
 {
 tCompressor* c = &leaf.tCompressorRegistry[leaf.registryIndex[T_COMPRESSOR]++];
 
 c->tauAttack = tauAttack;
 c->tauRelease = tauRelease;
 
 c->x_G[0] = 0.0f, c->x_G[1] = 0.0f,
 c->y_G[0] = 0.0f, c->y_G[1] = 0.0f,
 c->x_T[0] = 0.0f, c->x_T[1] = 0.0f,
 c->y_T[0] = 0.0f, c->y_T[1] = 0.0f;
 
 c->T = 0.0f; // Threshold
 c->R = 1.0f; // compression Ratio
 c->M = 0.0f; // decibel Make-up gain
 c->W = 0.0f; // decibel Width of knee transition
 
 return c;
 }
 */
void tCompressor_create(tMempool** const mp, tCompressor** const comp)
{
    ALLOC_FROM_POOL(tCompressor, comp, mp);
}

void tCompressor_init(LEAF* const leaf, tCompressor* const c)
{

    c->sampleRate = leaf->sampleRate;
    
    c->tauAttack = expf(-1.0f/(0.001f * 50.0f * c->sampleRate));
    c->tauRelease = expf(-1.0f/(0.001f * 100.0f * c->sampleRate));
    
    c->isActive = 0;
    c->x_G[0] = 0.0f;
    c->x_G[1] = 0.0f;
    c->y_G[0] = 0.0f;
    c->y_G[1] = 0.0f;
    c->x_T[0] = 0.0f;
    c->x_T[1] = 0.0f;
    c->y_T[0] = 0.0f;
    c->y_T[1] = 0.0f;
    c->T = 0.0f; // Threshold
    c->R = 0.5f; // compression Ratio
    c->invR = 2.0f; //inverse of ratio
    c->M = 3.0f; // decibel Make-up gain
    c->W = 1.5f; // decibel Width of knee transition
    c->inv4W = 1.0f / (4.0f * c->W) ;
    


}

void tCompressor_free (tCompressor** const comp)
{
    tCompressor* c = *comp;
    
    mpool_free((char*)c, c->mempool);
}

float tCompressor_tick(tCompressor* const c, float in)
{
    float slope, overshoot;
    
    float in_db = LEAF_clip(-90.0f, fasteratodb(fastabsf(in)), 0.0f);
    float out_db = 0.0f;
    
    c->y_T[1] = c->y_T[0];
    
    slope = 1.0f - c->invR; // feed-forward topology;
    
    overshoot = in_db - c->T;
    

    if (overshoot <= -(c->W))
    {
        out_db = in_db;
        c->isActive = 0;
    }
    else if ((overshoot > -(c->W)) && (overshoot < (c->W)))
    {
        float squareit = (overshoot + c->W);
        out_db = in_db + slope * ((squareit * squareit) * c->inv4W); // .^ 2 ???
        c->isActive = 1;
    }
    else
    {
        out_db = in_db + slope * overshoot;
        c->isActive = 1;
    }
/*  // simpler hard-knee version
    if (overshoot <= 0.0f)
    {
        out_db = in_db;
        c->isActive = 0;
    }
    else
    {
        out_db = in_db + slope * overshoot;
        c->isActive = 1;
    }
    */
    c->x_T[0] = out_db - in_db;
    if (c->x_T[0] > c->y_T[1])
        c->y_T[0] = c->tauAttack * c->y_T[1] + (1.0f-c->tauAttack) * c->x_T[0];
    else
        c->y_T[0] = c->tauRelease * c->y_T[1] + (1.0f-c->tauRelease) * c->x_T[0];
    float attenuation = fasterdbtoa(c->M - c->y_T[0]);
    return attenuation * in;
}

//requires tables to be set with set function
//more efficient without soft knee calculation
float tCompressor_tickWithTable(tCompressor* const c, float in)
{
    float slope, overshoot;

    in = fastabsf(in);
    int inAmpIndex = LEAF_clip (0, (in * c->atodbScalar) - c->atodbOffset, c->atodbTableSizeMinus1);
    float in_db = c->atodbTable[inAmpIndex];
    float out_db = 0.0f;

    c->y_T[1] = c->y_T[0];

    slope = 1.0f - c->invR; // feed-forward topology;

    overshoot = in_db - c->T;


    if (overshoot <= -(c->W))
    {
        out_db = in_db;
        c->isActive = 0;
    }
    else if ((overshoot > -(c->W)) && (overshoot < (c->W)))
    {
        float squareit = (overshoot + c->W);
        out_db = in_db + slope * ((squareit * squareit) * c->inv4W); // .^ 2 ???
        c->isActive = 1;
    }
    else
    {
        out_db = in_db + slope * overshoot;
        c->isActive = 1;
    }

    c->x_T[0] = out_db - in_db;
    if (c->x_T[0] > c->y_T[1])
        c->y_T[0] = c->tauAttack * c->y_T[1] + (1.0f-c->tauAttack) * c->x_T[0];
    else
        c->y_T[0] = c->tauRelease * c->y_T[1] + (1.0f-c->tauRelease) * c->x_T[0];
    float attenuationDb = c->M - c->y_T[0];
   // tempdbToA = dbtoa(attenuationDb);
    int attenuationDbIndex = LEAF_clip (0, (attenuationDb * c->dbtoaScalar) - c->dbtoaOffset, c->dbtoaTableSizeMinus1);
    float attenuation = c->dbtoaTable[attenuationDbIndex];
    return attenuation * in;
}

//requires tables to be set with set function
float tCompressor_tickWithTableHardKnee(tCompressor* const c, float in)
{
    float slope, overshoot;

    in = fastabsf(in);
    int inAmpIndex = LEAF_clip (0, (in * c->atodbScalar) - c->atodbOffset, c->atodbTableSizeMinus1);
    float in_db = c->atodbTable[inAmpIndex];
    float out_db = 0.0f;

    c->y_T[1] = c->y_T[0];

    slope = 1.0f - c->invR; // feed-forward topology;

    overshoot = in_db - c->T;

  // simpler hard-knee version (more efficient)
    if (overshoot <= 0.0f)
    {
        out_db = in_db;
        c->isActive = 0;
    }
    else
    {
        out_db = in_db + slope * overshoot;
        c->isActive = 1;
    }

    c->x_T[0] = out_db - in_db;
    if (c->x_T[0] > c->y_T[1])
        c->y_T[0] = c->tauAttack * c->y_T[1] + (1.0f-c->tauAttack) * c->x_T[0];
    else
        c->y_T[0] = c->tauRelease * c->y_T[1] + (1.0f-c->tauRelease) * c->x_T[0];
    float attenuationDb = c->M - c->y_T[0];
   // tempdbToA = dbtoa(attenuationDb);
    int attenuationDbIndex = LEAF_clip (0, (attenuationDb * c->dbtoaScalar) - c->dbtoaOffset, c->dbtoaTableSizeMinus1);
    float attenuation = c->dbtoaTable[attenuationDbIndex];
    return attenuation * in;
}

void tCompressor_setTables(tCompressor* const c, float* atodb, float* dbtoa, float atodbMinIn, float atodbMaxIn, float dbtoaMinIn, float dbtoaMaxIn, int atodbTableSize, int dbtoaTableSize)
{
	c->atodbTable = atodb;
	c->dbtoaTable = dbtoa;

	c->atodbTableSizeMinus1 = atodbTableSize-1;
	c->dbtoaTableSizeMinus1 = dbtoaTableSize-1;

	c->atodbScalar = c->atodbTableSizeMinus1/(atodbMaxIn-atodbMinIn);
	c->atodbOffset = atodbMinIn * c->atodbScalar;


	c->dbtoaScalar = c->dbtoaTableSizeMinus1/(dbtoaMaxIn-dbtoaMinIn);
	c->dbtoaOffset = dbtoaMinIn * c->dbtoaScalar;

}

////c->tauAttack = 100;
//c->tauRelease = 100;
//
//c->isActive = 0;
//
//c->T = 0.0f; // Threshold
//c->R = 0.5f; // compression Ratio
//c->W = 3.0f; // decibel Width of knee transition
//c->M = 1.0f; // decibel Make-up gain
void tCompressor_setParams(tCompressor* const c, float thresh, float ratio, float knee, float makeup, float attack, float release)
{
    c->T = thresh;
    c->R = ratio;
    c->invR = 1.0f / ratio;
    c->W = knee * 0.5f;
    c->inv4W = 1.0f / (2.0f * knee);
    c->M = makeup;
    c->tauAttack = fastExp4(-1.0f/(0.001f * attack * c->sampleRate));
    c->tauRelease = fastExp4(-1.0f/(0.001f * release * c->sampleRate));
}

void tCompressor_setSampleRate(tCompressor* const c, float sampleRate)
{
    c->sampleRate = sampleRate;
}


/*Compressor Fast*/
void tCompressorFast_create(tMempool** const mp, tCompressorFast** const comp)
{
    ALLOC_FROM_POOL(tCompressorFast, comp, mp);
}

void tCompressorFast_init(LEAF* const leaf, tCompressorFast* const c)
{
    c->sampleRate = leaf->sampleRate;
    c->sampleRateMS = c->sampleRate / 1000.0f;
    c->threshold_log2 = -1.0f; // Threshold in log2 units (dB / 6.0205999f)
    c->slope = 0.66f;  //start with ratio of 3        // 1.0f - (1.0f / ratio)
    c->makeup_gain = 1.0f;    // Linear makeup gain
    float attack_sec = 20.0f; //in ms
    float release_sec = 20.0f; //in ms
    c->att_coeff = (1.0f - expf(-1.0f / (attack_sec * c->sampleRateMS))) ;      // 1.0f - expf(-1.0f / (attack_sec * sample_rate))
    c->rel_coeff = (1.0f - expf(-1.0f / (release_sec * c->sampleRateMS))) ;     // 1.0f - expf(-1.0f / (release_sec * sample_rate))
    c->env_log2 = -120.0f;       // Envelope state in log2 domain (init to -120.0f)
}

void tCompressorFast_free (tCompressorFast** const comp)
{
    tCompressorFast* c = *comp;
    mpool_free((char*)c, c->mempool);
}

float tCompressorFast_tick(tCompressorFast* const c, float in)
{
    const float thresh = c->threshold_log2;
    const float slope = c->slope;
    const float att = c->att_coeff;
    const float rel = c->rel_coeff;
    const float makeup = c->makeup_gain;
    float env = c->env_log2;

    // 1. Peak detection + floor to prevent log2(0) -> -inf/NaN
    float abs_in = fabsf(in) + 1e-12f;
    float level_log2 = fast_log2f(abs_in);

    // 2. Branchless Attack / Release coefficient selection (compiles to cmov/fsel)
    float coeff = (level_log2 > env) ? att : rel;
    env += coeff * (level_log2 - env);

    // 3. Branchless Gain Computer (Hard Knee)
    float over = fmaxf(0.0f, env - thresh);
    float gr_log2 = -over * slope;

    // 4. Convert gain reduction back to linear and apply
    float gain = fast_exp2f(gr_log2) * makeup;
    float out = in * gain;

    c->env_log2 = env;
    return out;
}

void    tCompressorFast_setAllParams             (tCompressorFast* const c, float thresh, float ratio, float makeup, float attack, float release)
{
    c->threshold_log2 = thresh; // Threshold in log2 units (dB / 6.0205999f)
    c->slope = 1.0f - (1.0f / ratio);  //start with ratio of 3        // 1.0f - (1.0f / ratio)
    c->makeup_gain = makeup;    // Linear makeup gain
    float attack_sec = attack; //in milliseconds
    float release_sec = release; //in milliseconds
    c->att_coeff = (1.0f - expf(-1.0f / (attack_sec * c->sampleRateMS))) ;      // 1.0f - expf(-1.0f / (attack_sec * sample_rate))
    c->rel_coeff = (1.0f - expf(-1.0f / (release_sec * c->sampleRateMS))) ;     // 1.0f - expf(-1.0f / (release_sec * sample_rate))
}

void    tCompressorFast_setThresh             (tCompressorFast* const c, float thresh)
{
    c->threshold_log2 = thresh * 0.1660964f; // Threshold in log2 units (dB / 6.0205999f)
}

void    tCompressorFast_setRatio             (tCompressorFast* const c, float ratio)
{
    c->slope = 1.0f - (1.0f / ratio);  //start with ratio of 3        // 1.0f - (1.0f / ratio)
}

void    tCompressorFast_setMakeup             (tCompressorFast* const c,float makeup)
{
    c->makeup_gain = makeup;    // Linear makeup gain
}

void    tCompressorFast_setAttack             (tCompressorFast* const c, float attack)
{
    c->att_coeff = (1.0f - expf(-1.0f / (attack * c->sampleRateMS))) ;      // 1.0f - expf(-1.0f / (attack_sec * sample_rate))
}

void    tCompressorFast_setRelease             (tCompressorFast* const c, float release)
{
    c->rel_coeff = (1.0f - expf(-1.0f / (release * c->sampleRateMS))) ;     // 1.0f - expf(-1.0f / (release_sec * sample_rate))
}


void    tCompressorFast_setSampleRate         (tCompressorFast* const comp, float sampleRate)
{
    comp->sampleRate = sampleRate;
    comp->sampleRateMS = sampleRate * 0.001f;
}


/*Compressor Fast*/
void tCompressorVariMu_create(tMempool** const mp, tCompressorVariMu** const comp)
{
    ALLOC_FROM_POOL(tCompressorVariMu, comp, mp);
}

void tCompressorVariMu_init(LEAF* const leaf, tCompressorVariMu* const c)
{
    c->sampleRate = leaf->sampleRate;
    c->overallScale = 2.0f;
    c->overallScale /= 44100.0f;
    c->overallScale *= c->sampleRate;
    c->invOverallScale = 1.0f / c->overallScale;
    c->intensity = 0.5f;
    c->threshold = 1.001f - (1.0f-powf(1.0f-c->intensity,3.0f));
    c->muMakeupGain = sqrtf(1.0f / c->threshold);
    c->muMakeupGain = (c->muMakeupGain + sqrtf(c->muMakeupGain))*0.5f;
    c->muMakeupGain = sqrtf(c->muMakeupGain);
    c->outGain = sqrtf(c->muMakeupGain);
    c->releaseUser = 0.5f;
    c->release = powf((1.15f-c->releaseUser),5.0f)*32768.0f;
    c->release *= c->invOverallScale;
    c->fastest = sqrtf(c->release);

    c->coefficient = 0.0f;
    c->previous = 0.0f;

    c->flip = 0;
    c->muVary = 1.0f;
    c->muAttack = 0.0f;
    c->muSpeedA = 10000.0f;
    c->muCoefficientA = 1.0f;
    c->muSpeedB = 10000.0f;
    c->muCoefficientB = 1.0f;
    c->muNewSpeed = 0.0f;
}

void tCompressorVariMu_free (tCompressorVariMu** const comp)
{
    tCompressorVariMu* c = *comp;
    mpool_free((char*)c, c->mempool);
}

float tCompressorVariMu_tick(tCompressorVariMu* const c, float inputSample)
{
    float squaredSample;

	if (fabsf(inputSample)<1.18e-23f) inputSample = 1.18e-17f;
	double drySample = inputSample;

	if (fabsf(inputSample) > fabsf(c->previous)) squaredSample = c->previous * c->previous;
	else squaredSample = inputSample * inputSample;
	c->previous = inputSample;
	inputSample *= c->muMakeupGain;

	if (c->flip)
	{
		if (fabsf(squaredSample) > c->threshold)
			{
				c->muVary = c->threshold / fabsf(squaredSample);
				c->muAttack = sqrtf(fabsf(c->muSpeedA));
				c->muCoefficientA = c->muCoefficientA * (c->muAttack-1.0f);
				if (c->muVary < c->threshold)
					{
						c->muCoefficientA = c->muCoefficientA + c->threshold;
					}
				else
					{
						c->muCoefficientA = c->muCoefficientA + c->muVary;
					}
				c->muCoefficientA = c->muCoefficientA / c->muAttack;
			}
		else
			{
				c->muCoefficientA = c->muCoefficientA * ((c->muSpeedA * c->muSpeedA)-1.0f);
				c->muCoefficientA = c->muCoefficientA + 1.0f;
				c->muCoefficientA = c->muCoefficientA / (c->muSpeedA * c->muSpeedA);
			}
		c->muNewSpeed = c->muSpeedA * (c->muSpeedA-1.0f);
		c->muNewSpeed = c->muNewSpeed + fabsf(squaredSample*c->release)+c->fastest;
		c->muSpeedA = c->muNewSpeed / c->muSpeedA;
	}
	else
	{
		if (fabsf(squaredSample) > c->threshold)
			{
				c->muVary = c->threshold / fabsf(squaredSample);
				c->muAttack = sqrtf(fabsf(c->muSpeedB));
				c->muCoefficientB = c->muCoefficientB * (c->muAttack-1.0f);
				if (c->muVary < c->threshold)
					{
						c->muCoefficientB = c->muCoefficientB + c->threshold;
					}
				else
					{
						c->muCoefficientB = c->muCoefficientB + c->muVary;
					}
				c->muCoefficientB = c->muCoefficientB / c->muAttack;
			}
		else
			{
				c->muCoefficientB = c->muCoefficientB * ((c->muSpeedB * c->muSpeedB)-1.0f);
				c->muCoefficientB = c->muCoefficientB + 1.0f;
				c->muCoefficientB = c->muCoefficientB / (c->muSpeedB * c->muSpeedB);
			}
		c->muNewSpeed = c->muSpeedB * (c->muSpeedB-1.0f);
		c->muNewSpeed = c->muNewSpeed + fabsf(squaredSample*c->release)+c->fastest;
		c->muSpeedB = c->muNewSpeed / c->muSpeedB;
	}
//got coefficients, adjusted speeds

	if (c->flip)
	{
	    c->coefficient = (c->muCoefficientA + powf(c->muCoefficientA,2.0f)) * 0.5f;
	    inputSample *= c->coefficient;
	}
	else
	{
		c->coefficient = (c->muCoefficientB + powf(c->muCoefficientB,2.0f)) * 0.5f;
		inputSample *= c->coefficient;
	}
	c->flip = !c->flip;

	return inputSample;
}

void    tCompressorVariMu_setAllParams             (tCompressorVariMu* const c, float intensity, float speed)
{
    c->intensity = intensity;
    c->threshold = 1.001f - (1.0f-powf(1.0f-c->intensity,3.0f));
    c->muMakeupGain = sqrtf(1.0f / c->threshold);
    c->muMakeupGain = (c->muMakeupGain + sqrtf(c->muMakeupGain))*0.5f;
    c->muMakeupGain = sqrtf(c->muMakeupGain);
    c->outGain = sqrtf(c->muMakeupGain);
    c->releaseUser = speed;
    c->release = powf((1.15f-c->releaseUser),5.0f)*32768.0f;
    c->release *= c->invOverallScale;
    c->fastest = sqrtf(c->release);
}

void    tCompressorVariMu_setIntensity             (tCompressorVariMu* const c, float intensity)
{
    c->intensity = intensity;
    c->threshold = 1.001f - (1.0f-powf(1.0f-c->intensity,3.0f));
    c->muMakeupGain = sqrtf(1.0f / c->threshold);
    c->muMakeupGain = (c->muMakeupGain + sqrtf(c->muMakeupGain))*0.5f;
    c->muMakeupGain = sqrtf(c->muMakeupGain);
    c->outGain = sqrtf(c->muMakeupGain);
}

void    tCompressorVariMu_setSpeed             (tCompressorVariMu* const c, float speed)
{
    c->releaseUser = speed;
    c->release = powf((1.15f-c->releaseUser),5.0f)*32768.0f;
    c->release *= c->invOverallScale;
    c->fastest = sqrtf(c->release);
}


void    tCompressorVariMu_setSampleRate         (tCompressorVariMu* const c, float sampleRate)
{
    c->sampleRate = sampleRate;
    c->overallScale = 2.0f;
    c->overallScale /= 44100.0f;
    c->overallScale *= c->sampleRate;
    c->invOverallScale = 1.0f / c->overallScale;
    c->release = powf((1.15f-c->releaseUser),5.0f)*32768.0f;
    c->release *= c->invOverallScale;
    c->fastest = sqrtf(c->release);
}

/* Feedback Leveler */

void tFeedbackLeveler_create(tMempool** const mp, tFeedbackLeveler** const fb)
{
    ALLOC_FROM_POOL(tFeedbackLeveler, fb, mp);
}

void tFeedbackLeveler_init(LEAF* const leaf, tFeedbackLeveler* const p, float targetLevel, float factor, float strength, int mode)
{

p->curr=0.0f;
    p->targetLevel=targetLevel;
    tPowerFollower_init(leaf,&p->pwrFlw, factor);
    p->mode=mode;
    p->strength=strength;

}

void tFeedbackLeveler_free (tFeedbackLeveler** const fb)
{
    tFeedbackLeveler* p = *fb;
    
    mpool_free((char*)p, p->mempool);
    p = NULL;
}

void     tFeedbackLeveler_setStrength(tFeedbackLeveler* const p, float strength)
{    // strength is how strongly level diff is affecting the amp ratio
    // try 0.125 for a start
    p->strength=strength;
}

void     tFeedbackLeveler_setFactor(tFeedbackLeveler* const p, float factor)
{
    tPowerFollower_setFactor(&p->pwrFlw,factor);
}

void     tFeedbackLeveler_setMode(tFeedbackLeveler* const p, int mode)
{    // 0 for decaying with upwards lev limiting, 1 for constrained absolute level (also downwards limiting)
    p->mode=mode;
}

float   tFeedbackLeveler_tick(tFeedbackLeveler* const p, float input)
{
    float levdiff=(tPowerFollower_tick(&p->pwrFlw, input)-p->targetLevel);
    if (p->mode==0 && levdiff<0.0f) levdiff=0.0f;
    p->curr=input*(1.0f-p->strength*levdiff);
    return p->curr;
}

float   tFeedbackLeveler_sample(tFeedbackLeveler* const p)
{
    return p->curr;
}


void     tFeedbackLeveler_setTargetLevel   (tFeedbackLeveler* const p, float TargetLevel)
{
    p->targetLevel=TargetLevel;
}


void tThreshold_create(tMempool** const mp, tThreshold** const th)
{
    ALLOC_FROM_POOL(tThreshold, th, mp);
}

void tThreshold_init(LEAF* const leaf, tThreshold* const t, float low, float high)
{

t->highThresh = high;
    t->lowThresh = low;

    t->currentValue = 0;

}

void tThreshold_free (tThreshold** const th)
{
    tThreshold* t = *th;

    mpool_free((char*)t, t->mempool);
}

int tThreshold_tick(tThreshold* const t, float in)
{
    if (in >= t->highThresh)
    {
    	t->currentValue = 1;
    }
    else if (in <= t->lowThresh)
	{
    	t->currentValue = 0;
	}

    return t->currentValue;
}

void tThreshold_setLow(tThreshold* const t, float low)
{
    t->lowThresh = low;
}

void tThreshold_setHigh(tThreshold* const t, float high)
{
    t->highThresh = high;
}
