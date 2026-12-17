/*
 ==============================================================================
 
 leaf-global.h
 Created: 24 Oct 2019 2:24:38pm
 Author:  Matthew Wang
 
 ==============================================================================
 */

#ifndef LEAF_GLOBAL_H_INCLUDED
#define LEAF_GLOBAL_H_INCLUDED

    #ifdef __cplusplus
extern "C" {
#endif
    
#include "leaf-mempool.h"
    
#if _WIN32 || _WIN64
#include "..\leaf-config.h"
#else
#include "../leaf-config.h"
#include "stdint.h"
#endif
    typedef struct tLookupTable tLookupTable;

    /*!
     * @ingroup leaf
     * @brief Struct for an instance of LEAF.
     */
    
    struct LEAF
    {
        ///@{
        float   sampleRate; //!< The current audio sample rate. Set with LEAF_setSampleRate().
        float   invSampleRate; //!< The inverse of the current sample rate.
        float   twoPiTimesInvSampleRate; //!<  Two-pi times the inverse of the current sample rate.
        float   (*random)(void); //!< A pointer to the random() function provided on initialization.
        int     clearOnAllocation; //!< A flag that determines whether memory allocated from the LEAF memory pool will be cleared.
        tMempool* mempool; //!< The default LEAF mempool object.
        tMempool _internal_mempool;
        size_t header_size; //!< The size in bytes of memory region headers within mempools.
        void (*errorCallback)(LEAF* const, LEAFErrorType); //!< A pointer to the callback function for LEAF errors. Can be set by the user.
        int     errorState[LEAFErrorNil]; //!< An array of flags that indicate which errors have occurred.
        unsigned int allocCount; //!< A count of LEAF memory allocations.
        unsigned int freeCount; //!< A count of LEAF memory frees.
        unsigned int uuid;
        tLookupTable* lfoRateTable;
        tLookupTable* mtofTable;
        tLookupTable* ftomTable;
        tLookupTable* envTimeTable;
        tLookupTable* resTable;
        tLookupTable* glideTimeTable;
        tLookupTable* gainAmpTable;
        tLookupTable* decayExpBuffer;
        tLookupTable* filtFreqTable;
        tLookupTable* delayTimeTable;
        tLookupTable* WCShaperTable;
        tLookupTable* WCShaperTableO;
        tLookupTable* WCShaperTableE;



        ///@}
    };
    //==============================================================================
    
#ifdef __cplusplus
}
#endif

#endif  // LEAF_GLOBAL_H_INCLUDED

//==============================================================================


