/*==============================================================================
 
 leaf-dynamics.h
 Created: 30 Nov 2018 11:57:05am
 Author:  airship
 
 ==============================================================================*/

#ifndef LEAF_DYNAMICS_H_INCLUDED
#define LEAF_DYNAMICS_H_INCLUDED


#ifdef __cplusplus
extern "C" {
#endif
    
    //==============================================================================
    
#include "leaf-global.h"
#include "leaf-mempool.h"
#include "leaf-analysis.h"
    
    /*!
     * @internal
     * Header.
     * @include leaf-dynamics.h
     * @example leaf-dynamics.c
     * An example.
     */
    
    //==============================================================================
    
    /*!
     @defgroup tcompressor tCompressor
     @ingroup dynamics
     @brief Standard compressor.
     @{
     
     @fn void    tCompressor_init(tCompressor* const, LEAF* const leaf)
     @brief Initialize a tCompressor to the default mempool of a LEAF instance.
     @param compressor A pointer to the tCompressor to initialize.
     @param leaf A pointer to the leaf instance.
     
     @fn void    tCompressor_init                 (tMempool** const)
     @brief Initialize a tCompressor to a specified mempool.
     @param compressor A pointer to the tCompressor to initialize.
     @param mempool A pointer to the tMempool to use.
     
     @fn void    tCompressor_free(tCompressor** const)
     @brief Free a tCompressor from its mempool.
     @param compressor A pointer to the tCompressor to free.
     
     @fn float   tCompressor_tick        (tCompressor* const, tCompressor** const, float input)
     @brief
     @param compressor A pointer to the relevant tCompressor.
     
     @} */
   
    typedef struct tCompressor
    {
        
        tMempool* mempool;
        
        float tauAttack, tauRelease;
        float T, R, W, M; // Threshold, compression Ratio, decibel Width of knee transition, decibel Make-up gain
        float invR;
        float inv4W;
        float x_G[2], y_G[2], x_T[2], y_T[2];
        
        int isActive;
        
        float sampleRate;
        float* atodbTable;
        float* dbtoaTable;
        float atodbScalar;
        float dbtoaScalar;
        float atodbOffset;
        float dbtoaOffset;
        int atodbTableSizeMinus1;
        int dbtoaTableSizeMinus1;
        
    } tCompressor;

    void    tCompressor_create               (tMempool** const mempool, tCompressor** const);
    void    tCompressor_init                 (LEAF* const leaf, tCompressor* const);
    void    tCompressor_free                  (tCompressor** const);
    
    float  tCompressor_tick                  (tCompressor* const, float input);
    float  tCompressor_tickWithTable         (tCompressor* const comp, float in);
    float  tCompressor_tickWithTableHardKnee (tCompressor* const comp, float in);

    void    tCompressor_setTables             (tCompressor* const comp, float* atodb, float* dbtoa, float atodbMinIn, float atodbMaxIn, float dbtoaMinIn, float dbtoaMaxIn, int atodbTableSize, int dbtoaTableSize);
    void    tCompressor_setParams             (tCompressor* const comp, float thresh, float ratio, float knee, float makeup, float attack, float release);
    void    tCompressor_setSampleRate         (tCompressor* const comp, float sampleRate);


   //==============================================================================

    /*!
     @defgroup tcompressorFast tCompressorFast
     @ingroup dynamics
     @brief Standard compressor with a more efficient implementation.
     @{

 */





    typedef struct tCompressorFast
    {

        tMempool* mempool;
        float sampleRate;
        float sampleRateMS;
        float threshold_log2; // Threshold in log2 units (dB / 6.0205999f)
        float slope;          // 1.0f - (1.0f / ratio)
        float makeup_gain;    // Linear makeup gain
        float att_coeff;      // 1.0f - expf(-1.0f / (attack_sec * sample_rate))
        float rel_coeff;      // 1.0f - expf(-1.0f / (release_sec * sample_rate))
        float env_log2;       // Envelope state in log2 domain (init to -120.0f)

    } tCompressorFast;

    void    tCompressorFast_create               (tMempool** const mempool, tCompressorFast** const);
    void    tCompressorFast_init                 (LEAF* const leaf, tCompressorFast* const);
    void    tCompressorFast_free                  (tCompressorFast** const);
    float  tCompressorFast_tick                  (tCompressorFast* const, float input);
    void    tCompressorFast_setAllParams             (tCompressorFast* const comp, float thresh, float ratio, float makeup, float attack, float release);
    void    tCompressorFast_setThresh            (tCompressorFast* const comp, float thresh);
    void    tCompressorFast_setRatio            (tCompressorFast* const comp, float ratio);
    void    tCompressorFast_setMakeup            (tCompressorFast* const comp, float makeup);
    void    tCompressorFast_setAttack            (tCompressorFast* const comp, float attack);
    void    tCompressorFast_setRelease            (tCompressorFast* const comp, float release);
    void    tCompressorFast_setSampleRate         (tCompressorFast* const comp, float sampleRate);


typedef struct tCompressorVariMu
{

    tMempool* mempool;
    float sampleRate;
    float overallScale;
    float invOverallScale;
    float threshold;
    float intensity;
    float speed;
    float muMakeupGain;
    float outGain;
    float release;
    float releaseUser;
    float fastest;
    float coefficient;
    float previous;
    uint32_t flip;
    float muVary;
    float muAttack;
    float muSpeedA;
    float muCoefficientA;
    float muSpeedB;
    float muCoefficientB;
    float muNewSpeed;
} tCompressorVariMu;

void    tCompressorVariMu_create               (tMempool** const mempool, tCompressorVariMu** const);
void    tCompressorVariMu_init                 (LEAF* const leaf, tCompressorVariMu* const);
void    tCompressorVariMu_free                  (tCompressorVariMu** const);
float  tCompressorVariMu_tick                  (tCompressorVariMu* const, float input);
void    tCompressorVariMu_setAllParams             (tCompressorVariMu* const c, float intensity, float speed);
void    tCompressorVariMu_setIntensity             (tCompressorVariMu* const c, float intensity);
void    tCompressorVariMu_setSpeed             (tCompressorVariMu* const c, float speed);
void    tCompressorVariMu_setSampleRate         (tCompressorVariMu* const c, float sampleRate);


    /*!
     @defgroup tfeedbackleveler tFeedbackLeveler
     @ingroup dynamics
     @brief An auto VCA that you put into a feedback circuit to make it stay at the same level.
     @details An auto VCA that you put into a feedback circuit to make it stay at the same level. It can enforce level bidirectionally (amplifying and attenuating as needed) or just attenutating. The former option allows for infinite sustain strings, for example, while the latter option allows for decaying strings, which can never exceed a specific level.
     @{
     
     @fn void tFeedbackLeveler_init(tFeedbackLeveler* const, float targetLevel, float factor, float strength, int mode, LEAF* const leaf)
     @brief Initialize a tFeedbackLeveler to the default mempool of a LEAF instance.
     @param leveler A pointer to the tFeedbackLeveler to initialize.
     @param leaf A pointer to the leaf instance.
     
     @fn void    tFeedbackLeveler_init                 (tMempool** const)
     @brief Initialize a tFeedbackLeveler to a specified mempool.
     @param leveler A pointer to the tFeedbackLeveler to initialize.
     @param mempool A pointer to the tMempool to use.
     
     @fn void    tFeedbackLeveler_free(tFeedbackLeveler** const)
     @brief Free a tFeedbackLeveler from its mempool.
     @param leveler A pointer to the tFeedbackLeveler to free.
     
     @fn float   tFeedbackLeveler_tick           (tFeedbackLeveler* const, tFeedbackLeveler** const, float targetLevel, float factor, float strength, int mode, float input)
     @brief
     @param leveler A pointer to the relevant tFeedbackLeveler.
     
     @fn float   tFeedbackLeveler_sample         (tFeedbackLeveler* const)
     @brief
     @param leveler A pointer to the relevant tFeedbackLeveler.
     
     @fn void    tFeedbackLeveler_setTargetLevel (tFeedbackLeveler* const, float TargetLevel)
     @brief
     @param leveler A pointer to the relevant tFeedbackLeveler.
     
     @fn void    tFeedbackLeveler_setFactor      (tFeedbackLeveler* const, float factor)
     @brief
     @param leveler A pointer to the relevant tFeedbackLeveler.
     
     @fn void    tFeedbackLeveler_setMode        (tFeedbackLeveler* const, int mode)
     @brief
     @param leveler A pointer to the relevant tFeedbackLeveler.
     @param mode 0 for upwards limiting only, 1 for biderctional limiting
    
     @fn void    tFeedbackLeveler_setStrength    (tFeedbackLeveler* const, float strength)
     @brief
     @param leveler A pointer to the relevant tFeedbackLeveler.
     
     @} */
    
    typedef struct tFeedbackLeveler
    {

        tMempool* mempool;
        float targetLevel;    // target power level
        float strength;        // how strongly level difference affects the VCA
        int      mode;            // 0 for upwards limiting only, 1 for biderctional limiting
        float curr;
        tPowerFollower pwrFlw;    // internal power follower needed for level tracking
        
    } tFeedbackLeveler;

    void    tFeedbackLeveler_create               (tMempool** const mempool, tFeedbackLeveler** const);
    void    tFeedbackLeveler_init                 (LEAF* const leaf, tFeedbackLeveler* const, float targetLevel, float factor, float strength, int mode);
    void    tFeedbackLeveler_free           (tFeedbackLeveler** const);
    
    float  tFeedbackLeveler_tick           (tFeedbackLeveler* const, float input);

    float  tFeedbackLeveler_sample         (tFeedbackLeveler* const);
    void    tFeedbackLeveler_setTargetLevel (tFeedbackLeveler* const, float TargetLevel);
    void    tFeedbackLeveler_setFactor      (tFeedbackLeveler* const, float factor);
    void    tFeedbackLeveler_setMode        (tFeedbackLeveler* const, int mode); // 0 for upwards limiting only, 1 for biderctional limiting
    void    tFeedbackLeveler_setStrength    (tFeedbackLeveler* const, float strength);
    
    //==============================================================================
    

    /*!
     @defgroup tthreshold tThreshold
     @ingroup dynamics
     @brief Threshold with hysteresis (like Max/MSP thresh~ object)
     @{
     
     @fn void    tThreshold_init(tThreshold* const, float low, float high, LEAF* const leaf)
     @brief Initialize a tThreshold to the default mempool of a LEAF instance.
     @param threshold A pointer to the tThreshold to initialize.
     @param leaf A pointer to the leaf instance.
     
     @fn void    tThreshold_init                 (tMempool** const)
     @brief Initialize a tThreshold to a specified mempool.
     @param threshold A pointer to the tThreshold to initialize.
     @param mempool A pointer to the tMempool to use.
     
     @fn void    tThreshold_free(tThreshold** const)
     @brief Free a tThreshold from its mempool.
     @param threshold A pointer to the tThreshold to free.
     
     @fn int   tThreshold_tick        (tThreshold* const, tThreshold** const, float low, float high, float input)
     @brief
     @param threshold A pointer to the relevant tThreshold.
     
     @fn void   tThreshold_setLow        (tThreshold* const, float low)
     @brief
     @param threshold A pointer to the relevant tThreshold.
     
     @fn void   tThreshold_setHigh       (tThreshold* const, float high)
     @brief
     @param threshold A pointer to the relevant tThreshold.
     
     @} */

    typedef struct tThreshold
    {

        tMempool* mempool;
        float highThresh, lowThresh;
		int currentValue;
    } tThreshold;

    void    tThreshold_create               (tMempool** const mempool, tThreshold** const);
    void    tThreshold_init                 (LEAF* const leaf, tThreshold* const, float low, float high);
    void    tThreshold_free        (tThreshold** const);

    int    tThreshold_tick         (tThreshold* const, float input);

    void   tThreshold_setLow       (tThreshold* const, float low);
    void   tThreshold_setHigh      (tThreshold* const, float high);


    //////======================================================================

#ifdef __cplusplus
}
#endif

#endif // LEAF_DYNAMICS_H_INCLUDED

//==============================================================================

