/*
    GenericMenger.h - Generic Menger recursive construction parameters.
    
    Mathematical parameters are independent of the 3D viewing,
    lighting and perspective configuration.

    Written in Microsoft Visual C++ by Paul de Leeuw.
*/

#pragma once

#include <stddef.h>

/**************************************************************************
    Maximum number of child positions in a recursive construction.
**************************************************************************/

constexpr int MAX_GENERIC_MENGER_DIRECTIONS = 64;

struct GenericMengerParams
    {
    int RecursionDepth;
    int FaceColour;
    int CentralObjectType;
    int ChildObjectType;
    int ChildArrangement;
    double ChildScale;
    double ReductionFactor;
    double ChildSpacing;
    int CentralObjectRule;
    int ColourMode;
    };

// One child direction in three-dimensional space.
struct GenericMengerDirection
    {
    double x, y, z;
    };

// One generated geometric primitive.
struct GenericMengerPrimitive
    {
    double x, y, z;
    double size;
    int ObjectType;
    int ConstructionStage;
    int ScaleLevel;
    int ChildDirection;
    int RootDirection;
    };

// Rendering callback.
typedef bool(*GenericMengerRenderFn)(const GenericMengerPrimitive&, void*);

const	char	*ValidateGenericMengerParams(const GenericMengerParams& Params);
int		GetGenericMengerDirections(int Arrangement, GenericMengerDirection* Directions, int CentralObjectType = 1);
bool		GenerateGenericMenger(const GenericMengerParams& Params, GenericMengerRenderFn RenderPrimitive, void* Context);
bool		CountGenericMengerPrimitives(const GenericMengerParams& Params, size_t& Count);

