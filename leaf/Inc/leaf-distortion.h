/*==============================================================================
 
 leaf-distortion.h
 Created: 25 Oct 2019 10:23:28am
 Author:  Matthew Wang
 
 ==============================================================================*/

#ifndef LEAF_DISTORTION_H_INCLUDED
#define LEAF_DISTORTION_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif
    
    //==============================================================================
    
#include "leaf-global.h"
#include "leaf-mempool.h"
#include "leaf-math.h"
#include "leaf-filters.h"
    
    /*!
     * @internal
     * Header.
     * @include basic-oscillators.h
     * @example basic-oscillators.c
     * An example.
     */
    
    //==============================================================================
    
    /*!
     @defgroup tsamplereducer tSampleReducer
     @ingroup distortion
     @brief Sample rate reducer.
     @{
     
     @fn void    tSampleReducer_init(tSampleReducer* const, LEAF* const leaf)
     @brief Initialize a tSampleReducer to the default mempool of a LEAF instance.
     @param reducer A pointer to the tSampleReducer to initialize.
     @param leaf A pointer to the leaf instance.
     
     @fn void    tSampleReducer_init                 (tMempool** const)
     @brief Initialize a tSampleReducer to a specified mempool.
     @param reducer A pointer to the tSampleReducer to initialize.
     @param mempool A pointer to the tMempool to use.
     
     @fn void    tSampleReducer_free(tSampleReducer** const)
     @brief Free a tSampleReducer from its mempool.
     @param reducer A pointer to the tSampleReducer to free.
     
     @fn float   tSampleReducer_tick    (tSampleReducer* const, tSampleReducer** const, float input)
     @brief
     @param reducer A pointer to the relevant tSampleReducer.
     
     @fn void    tSampleReducer_setRatio (tSampleReducer* const, float ratio)
     @brief
     @param reducer A pointer to the relevant tSampleReducer.
     ￼￼￼
     @} */
    
    typedef struct tSampleReducer
    {
        tMempool* mempool;
        float invRatio;
        float hold;
        uint32_t count;
    } tSampleReducer;

    void    tSampleReducer_create               (tMempool** const mempool, tSampleReducer** const);
    void    tSampleReducer_init                 (LEAF* const leaf, tSampleReducer* const);
    void    tSampleReducer_free       (tSampleReducer** const);
    
    float  tSampleReducer_tick       (tSampleReducer* const, float input);
    void    tSampleReducer_setRatio   (tSampleReducer* const, float ratio);
    
    //==============================================================================
    
    /*!
     @defgroup toversampler tOversampler
     @ingroup distortion
     @brief Oversampler.
     @{
     
     @fn void    tOversampler_init(tOversampler* const, int order, int extraQuality, LEAF* const leaf)
     @brief Initialize a tOversampler to the default mempool of a LEAF instance.
     @param oversampler A pointer to the tOversampler to initialize.
     @param leaf A pointer to the leaf instance.
     
     @fn void    tOversampler_init                 (tMempool** const)
     @brief Initialize a tOversampler to a specified mempool.
     @param oversampler A pointer to the tOversampler to initialize.
     @param mempool A pointer to the tMempool to use.
     
     @fn void    tOversampler_free(tOversampler** const)
     @brief Free a tOversampler from its mempool.
     @param oversampler A pointer to the tOversampler to free.
     
     @fn void    tOversampler_upsample       (tOversampler* const, tOversampler** const, int order, int extraQuality, float input, float* output)
     @brief
     @param oversampler A pointer to the relevant tOversampler.
     
     @fn float   tOversampler_downsample     (tOversampler* const os, float* input)
     @brief
     @param oversampler A pointer to the relevant tOversampler.
     
     @fn float   tOversampler_tick           (tOversampler* const, float input, float* oversample, float (*effectTick)(float))
     @brief
     @param oversampler A pointer to the relevant tOversampler.
     
     @fn void    tOversampler_setRatio       (tOversampler* const, int ratio)
     @brief
     @param oversampler A pointer to the relevant tOversampler.
     @param ratio
     
     @fn int     tOversampler_getLatency     (tOversampler* const os)
     @brief
     @param oversampler A pointer to the relevant tOversampler.
     ￼￼￼
     @} */
    
    typedef struct tOversampler tOversampler;


    void    tOversampler_create               (tMempool** const mempool, tOversampler** const);
    void    tOversampler_init                 (LEAF* const leaf, tOversampler* const, int order, int extraQuality);
    void    tOversampler_free           (tOversampler** const);

    float  tOversampler_tick           (tOversampler* const, float input, float* oversample, float (*effectTick)(float));

    void    tOversampler_upsample       (tOversampler* const, float input, float* output);
    float  tOversampler_downsample     (tOversampler* const, float* input);
    void    tOversampler_setRatio       (tOversampler* const, int ratio);
    void    tOversampler_setQuality     (tOversampler* const, int quality);
    int     tOversampler_getLatency     (tOversampler* const);
    
    //==============================================================================
/*!
 @defgroup tWavefolder tWavefolder
 @ingroup distortion
 @brief more efficient and simpler wavefolder.
 @{
 
 @fn void    tWavefolder_init(tWavefolder* const, LEAF* const leaf)
 @brief Initialize a tWavefolder to the default mempool of a LEAF instance.
 @param wavefolder A pointer to the tWavefolder to initialize.
 @param leaf A pointer to the leaf instance.
 
 @fn void    tWavefolder_init                 (tMempool** const)
 @brief Initialize a tWavefolder to a specified mempool.
 @param wavefolder A pointer to the tWavefolder to initialize.
 @param mempool A pointer to the tMempool to use.
 
 @fn void    tWavefolder_free(tWavefolder** const)
 @brief Free a tWavefolder from its mempool.
 @param wavefolder A pointer to the tWavefolder to free.
 
 @fn float   tWavefolder_tick    (tWavefolder* const, tWavefolder** const, float samp)
 @brief
 @param wavefolder A pointer to the relevant tWavefolder.
 ￼￼￼
 @} */

typedef struct tWavefolder
{

    tMempool* mempool;
    
    float FBsample;
    float gain;
    float offset;
    float foldDepth;
    float FBAmount;
    float invFBAmount;
    float FFAmount;
    tHighpass  dcBlock;
} tWavefolder;

void    tWavefolder_create               (tMempool** const mempool, tWavefolder** const);
void    tWavefolder_init                 (LEAF* const leaf, tWavefolder* const, float ffAmount, float fbAmount, float foldDepth);
void    tWavefolder_free         (tWavefolder** const);

float  tWavefolder_tick         (tWavefolder* const, float samp);

void    tWavefolder_setFFAmount  (tWavefolder* const wf, float ffAmount);
void    tWavefolder_setFBAmount  (tWavefolder* const wf, float fbAmount);
void    tWavefolder_setFoldDepth (tWavefolder* const wf, float foldDepth);
void    tWavefolder_setOffset    (tWavefolder* const wf, float offset);
void    tWavefolder_setGain      (tWavefolder* const wf, float gain);


//==============================================================================
    
    /*!
     @defgroup tlockhartwavefolder tLockhartWavefolder
     @ingroup distortion
     @brief Analog model wavefolder.
     @{
     
     @fn void    tLockhartWavefolder_init(tLockhartWavefolder* const, LEAF* const leaf)
     @brief Initialize a tLockhartWavefolder to the default mempool of a LEAF instance.
     @param wavefolder A pointer to the tLockhartWavefolder to initialize.
     @param leaf A pointer to the leaf instance.
     
     @fn void    tLockhartWavefolder_init                 (tMempool** const)
     @brief Initialize a tLockhartWavefolder to a specified mempool.
     @param wavefolder A pointer to the tLockhartWavefolder to initialize.
     @param mempool A pointer to the tMempool to use.
     
     @fn void    tLockhartWavefolder_free(tLockhartWavefolder** const)
     @brief Free a tLockhartWavefolder from its mempool.
     @param wavefolder A pointer to the tLockhartWavefolder to free.
     
     @fn float   tLockhartWavefolder_tick    (tLockhartWavefolder* const, tLockhartWavefolder** const, float samp)
     @brief
     @param wavefolder A pointer to the relevant tLockhartWavefolder.
     ￼￼￼
     @} */
    
    typedef struct tLockhartWavefolder
    {

        tMempool* mempool;
        
        double Ln1;
        double Fn1;
        double xn1;

        double RL;
        double R;
        double VT;
        double Is;

        double a;
        double b;
        double d;

        // Antialiasing error threshold
        double AAthresh;
        double half_a;
        double longthing;

        double LambertThresh, w, expw, p, r, s, myerr;
        double l;
        double u, Ln, Fn;
        double tempsDenom;
        double tempErrDenom;
        double tempOutDenom;

    } tLockhartWavefolder;

    void    tLockhartWavefolder_create               (tMempool** const mempool, tLockhartWavefolder** const);
    void    tLockhartWavefolder_init                 (LEAF* const leaf, tLockhartWavefolder* const);
    void    tLockhartWavefolder_free       (tLockhartWavefolder** const);
    
    float  tLockhartWavefolder_tick       (tLockhartWavefolder* const, float samp);

    //==============================================================================

    /*!
     @defgroup tcrusher tCrusher
     @ingroup distortion
     @brief Bit depth and sampler rate degrader.
     @{
     
     @fn void    tCrusher_init(tCrusher* const, LEAF* const leaf)
     @brief Initialize a tCrusher to the default mempool of a LEAF instance.
     @param crusher A pointer to the tCrusher to initialize.
     @param leaf A pointer to the leaf instance.f
     
     @fn void    tCrusher_init                 (tMempool** const)
     @brief Initialize a tCrusher to a specified mempool.
     @param crusher A pointer to the tCrusher to initialize.
     @param mempool A pointer to the tMempool to use.
     
     @fn void    tCrusher_free(tCrusher** const)
     @brief Free a tCrusher from its mempool.
     @param crusher A pointer to the tCrusher to free.
     
     @fn float   tCrusher_tick    (tCrusher* const, tCrusher** const, float input)
     @brief
     @param crusher A pointer to the relevant tCrusher.
     
     @fn void    tCrusher_setOperation (tCrusher* const, float op)
     @brief
     @param crusher A pointer to the relevant tCrusher.
     @param operation 0.0 - 1.0
     
     @fn void    tCrusher_setQuality (tCrusher* const, float val)
     @brief
     @param crusher A pointer to the relevant tCrusher.
     @param quality 0.0 - 1.0
     
     @fn void    tCrusher_setRound (tCrusher* const, float rnd)
     @brief
     @param crusher A pointer to the relevant tCrusher.
     @param what division to round to
     
     @fn void    tCrusher_setSamplingRatio (tCrusher* const, float ratio)
     @brief
     @param crusher A pointer to the relevant tCrusher.
     @param sampling ratio
     ￼￼￼
     @} */
    
    typedef struct tCrusher
    {

        tMempool* mempool;
        float sr;
        float invSrTo48kRatio;
        float srr;
        float mult, div;
        float rnd;
        
        uint32_t  op; //which bitwise operation (0-7)
        
        float gain;
        tSampleReducer  sReducer;
        
    } tCrusher;

    void    tCrusher_create               (tMempool** const mempool, tCrusher** const);
    void    tCrusher_init                 (LEAF* const leaf, tCrusher* const);
    void    tCrusher_free             (tCrusher** const);
    
    float  tCrusher_tick             (tCrusher* const, float input);

    void    tCrusher_setOperation     (tCrusher* const, float op);
    void    tCrusher_setQuality       (tCrusher* const, float val);
    void    tCrusher_setRound         (tCrusher* const, float rnd);
    void    tCrusher_setSamplingRatio (tCrusher* const, float ratio);
    void    tCrusher_setSampleRate (tCrusher* const c, float sr);
    //==============================================================================

typedef struct tTubeDistortion
{

    tMempool* mempool;
    float lastSample;
    float multistage;
    float warmth;
    float invWarmth;
    float aura;
    float wet;
    float dry;
    float gain;

} tTubeDistortion;

void    tTubeDistortion_create               (tMempool** const mempool, tTubeDistortion** const);
void    tTubeDistortion_init                 (LEAF* const leaf, tTubeDistortion* const);
void    tTubeDistortion_free             (tTubeDistortion** const);
float  tTubeDistortion_tick             (tTubeDistortion* const, float input);
void tTubeDistortion_setGain(tTubeDistortion* const c, float gain);
void tTubeDistortion_setMultistage(tTubeDistortion* const c, float multistage);
void tTubeDistortion_setWarmth(tTubeDistortion* const c, float warmth);
void tTubeDistortion_setAura(tTubeDistortion* const c, float aura);
void tTubeDistortion_setWet(tTubeDistortion* const c, float wet);


//==============================================================================

typedef struct tTubeDistortion2
{

    tMempool* mempool;
    float overallScale;
    float inputPad;
    float iterations;
    uint32_t powerFactor;
    float asymPad;
    float invAsymPad;
    float gainscaling;
    float outputscaling;
    float previousSampleA;
    float previousSampleB;
    float previousSampleC;
    float wet;
    float dry;
    float outputGain;

} tTubeDistortion2;

void    tTubeDistortion2_create               (tMempool** const mempool, tTubeDistortion2** const);
void    tTubeDistortion2_init                 (LEAF* const leaf, tTubeDistortion2* const);
void    tTubeDistortion2_free             (tTubeDistortion2** const);
float  tTubeDistortion2_tick             (tTubeDistortion2* const, float input);
void tTubeDistortion2_setOutputGain(tTubeDistortion2* const c, float gain);
void tTubeDistortion2_setInputGain(tTubeDistortion2* const c, float gain);
void tTubeDistortion2_setTube(tTubeDistortion2* const c, float tube);
void tTubeDistortion2_setWet(tTubeDistortion2* const c, float wet);
void tTubeDistortion2_setSampleRate(tTubeDistortion2* const c, float sr);

//==============================================================================

typedef struct tMackieEQ
{

    tMempool* mempool;
    float overallScale;
    float inTrim;
    float fpd;
    float gainHigh;
    float outHigh;
    float gainBass;
    float outBass;
    float iirAmountA;
    float iirAmountB;
    float iirBassMid;
    float iirMidHigh;
    float iirSampleA;
    float iirSampleB;
    float iirSampleC;
    float iirSampleD;
    float iirSampleE;
    float iirSampleF;
    float biquadA[11];
    float biquadB[11];
    float biquadC[11];
    float biquadD[11];
    float outputGain;

} tMackieEQ;

void    tMackieEQ_create               (tMempool** const mempool, tMackieEQ** const);
void    tMackieEQ_init                 (LEAF* const leaf, tMackieEQ* const);
void    tMackieEQ_free             (tMackieEQ** const);
float  tMackieEQ_tick             (tMackieEQ* const, float input);
void tMackieEQ_setOutputGain(tMackieEQ* const c, float gain);
void tMackieEQ_setInputGain(tMackieEQ* const c, float gain);
void tMackieEQ_setHigh(tMackieEQ* const c, float high);
void tMackieEQ_setLow(tMackieEQ* const c, float low);
void tMackieEQ_setSampleRate(tMackieEQ* const c, float sr);


#ifdef __cplusplus
}
#endif

#endif // LEAF_DISTORTION_H_INCLUDED

//==============================================================================


