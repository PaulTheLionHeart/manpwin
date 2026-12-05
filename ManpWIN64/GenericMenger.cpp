/*
    GenericMenger.cpp - Generic Menger recursive construction.

    Generate recursive three-dimensional geometric constructions
    using selectable primitives, child arrangements, scaling
    factors and central object rules.

    Independent of ManpWIN's rendering and viewing infrastructure.

    Written in Microsoft Visual C++ by Paul de Leeuw.
*/

#include "GenericMenger.h"
#include "MengerGeometry.h"
#include <cmath>

/**************************************************************************
    GetPolyhedralChildDirections()

    Generate child positions from the central object's geometry.

    6 - Vertices
    7 - Face centres
    8 - Edge midpoints
    9 - Vertices and face centres
    10 - Vertices and edge midpoints
    11 - Face centres and edge midpoints
    12 - Vertices, face centres and edge midpoints

    Spheres and absent central objects use cubic geometry.

    Shared edges are processed only once.
    Preserve the existing DD spacing convention.
**************************************************************************/

static int GetPolyhedralChildDirections(int Arrangement, int ObjectType, GenericMengerDirection* Directions)
    {
    static const double cubeVertices[8][3] =
	{
	{-0.5, -0.5, -0.5},
	{ 0.5, -0.5, -0.5},
	{ 0.5,  0.5, -0.5},
	{-0.5,  0.5, -0.5},
	{-0.5, -0.5,  0.5},
	{ 0.5, -0.5,  0.5},
	{ 0.5,  0.5,  0.5},
	{-0.5,  0.5,  0.5}
	};

    static const int cubeFaces[6][4] =
	{
	{0, 3, 2, 1},
	{4, 5, 6, 7},
	{0, 1, 5, 4},
	{1, 2, 6, 5},
	{2, 3, 7, 6},
	{3, 0, 4, 7}
	};

    const double(*vertices)[3] = nullptr;
    int vertexCount = 0;
    int faceCount = 0;

    const MengerPolyhedron *poly = GetMengerObjectPolyhedron(ObjectType);

    if (poly)
	{
	vertices = poly->vertices;
	vertexCount = poly->vertexCount;
	faceCount = poly->faceCount;
	}
    else
	{
	switch (ObjectType)
	    {
	    case 3:
		vertices = tetraVertices;
		vertexCount = 4;
		faceCount = 4;
		break;

	    case 7:
		vertices = pyramidVertices;
		vertexCount = 5;
		faceCount = 5;
		break;

	    case 8:
		vertices = prismVertices;
		vertexCount = 6;
		faceCount = 5;
		break;

	    default:
		vertices = cubeVertices;
		vertexCount = 8;
		faceCount = 6;
		break;
	    }
	}

    /**********************************************************************
	Obtain the vertex indices for the selected face.
    **********************************************************************/

    auto GetFace = [&](int face, int& faceSize) -> const int*
	{
	if (poly)
	    {
	    faceSize = poly->verticesPerFace;
	    return poly->faces[face];
	    }

	switch (ObjectType)
	    {
	    case 3:
		faceSize = 3;
		return tetraFaces[face];

	    case 7:
		faceSize = pyramidFaceSizes[face];
		return pyramidFaces[face];

	    case 8:
		faceSize = prismFaceSizes[face];
		return prismFaces[face];

	    default:
		faceSize = 4;
		return cubeFaces[face];
	    }
	};

    int count = 0;

    /**********************************************************************
	Vertices
    **********************************************************************/

    if (Arrangement == 6 || Arrangement == 9 || Arrangement == 10 || Arrangement == 12)
	{
	for (int i = 0; i < vertexCount; i++)
	    {
	    Directions[count++] =
		{
		2.0 * vertices[i][0],
		2.0 * vertices[i][1],
		2.0 * vertices[i][2]
		};
	    }
	}

    /**********************************************************************
	Face centres
    **********************************************************************/

    if (Arrangement == 7 || Arrangement == 9 || Arrangement == 11 || Arrangement == 12) 
	{
	for (int face = 0; face < faceCount; face++)
	    {
	    int faceSize;
	    const int *indices = GetFace(face, faceSize);

	    double x = 0.0;
	    double y = 0.0;
	    double z = 0.0;

	    for (int i = 0; i < faceSize; i++)
		{
		const int v = indices[i];

		x += vertices[v][0];
		y += vertices[v][1];
		z += vertices[v][2];
		}

	    const double scale = 2.0 / faceSize;

	    Directions[count++] = { x * scale, y * scale, z * scale };
	    }
	}

    /**********************************************************************
	Edge midpoints.

	Record each edge to avoid generating it twice.
    **********************************************************************/

    if (Arrangement == 8 || Arrangement == 10 || Arrangement == 11 || Arrangement == 12) 
	{
	bool EdgeUsed[20][20] = {};

	for (int face = 0; face < faceCount; face++)
	    {
	    int faceSize;
	    const int *indices = GetFace(face, faceSize);

	    for (int i = 0; i < faceSize; i++)
		{
		const int a = indices[i];
		const int b = indices[(i + 1) % faceSize];

		if (EdgeUsed[a][b])
		    continue;

		EdgeUsed[a][b] = true;
		EdgeUsed[b][a] = true;

		Directions[count++] =
		    {
		    vertices[a][0] + vertices[b][0],
		    vertices[a][1] + vertices[b][1],
		    vertices[a][2] + vertices[b][2]
		    };
		}
	    }
	}

    return count;
    }

/**************************************************************************
    Generate the child direction table.

    Arrangement:
        0 - Six faces
        1 - Eight corners
        2 - Twelve edges
        3 - Twenty Menger positions
        4 - All twenty-six neighbours
        5 - Four tetrahedral positions
        6 - Polyhedral vertices
        7 - Polyhedral face centres
        8 - Polyhedral edge midpoints
        9 - Polyhedral vertices and face centres
	10 - Vertices and edge midpoints
	11 - Face centres and edge midpoints
	12 - Vertices, face centres and edge midpoints

    The supplied array must accommodate
    MAX_GENERIC_MENGER_DIRECTIONS entries.
**************************************************************************/

int GetGenericMengerDirections(int Arrangement, GenericMengerDirection* Directions, int CentralObjectType)
    {
    int count = 0;

    if (Arrangement >= 6 && Arrangement <= 12)
        return GetPolyhedralChildDirections(Arrangement, CentralObjectType, Directions);

    if (Arrangement == 5)
        {
        Directions[count++] = { 1,  1,  1 };
        Directions[count++] = { 1, -1, -1 };
        Directions[count++] = {-1,  1, -1 };
        Directions[count++] = {-1, -1,  1 };

        return count;
        }

    for (int x = -1; x <= 1; x++)
        {
        for (int y = -1; y <= 1; y++)
            {
            for (int z = -1; z <= 1; z++)
                {
                const int axes = (x != 0) + (y != 0) + (z != 0);

                if (axes == 0)
                    continue;

                bool Include = false;

                switch (Arrangement)
                    {
                    case 0:
                        Include = (axes == 1);
                        break;

                    case 1:
                        Include = (axes == 3);
                        break;

                    case 2:
                        Include = (axes == 2);
                        break;

                    case 3:
                        Include = (axes >= 2);
                        break;

                    case 4:
                        Include = true;
                        break;
                    }

                if (Include)
                    Directions[count++] = { (double)x, (double)y, (double)z };
                }
            }
        }

    return count;
    }

/**************************************************************************
    Generate one recursive construction.

    At each construction stage:

	1. Calculate the current scaling and child spacing.
	2. Process the selected central object rule.
	3. Generate the surrounding recursive children.

    At stage zero, render the selected terminal primitive.

    Propagate cancellation through every recursion level.

    ChildDirection records the immediate parent-child direction.
    RootDirection records the first child branch taken from the root.
**************************************************************************/

static bool GenerateGenericMengerRecursive(double x, double y, double z,
    double size, int stage, int ObjectType,
    int ScaleLevel, int ChildDirection, int RootDirection,
    const GenericMengerParams& Params,
    const GenericMengerDirection* Directions, int DirectionCount,
    GenericMengerRenderFn RenderPrimitive, void* Context)
    {
    if (stage == 0)
	{
	if (ObjectType == 0)
	    return true;

	const GenericMengerPrimitive Primitive =
	    {
	    x, y, z, size,
	    ObjectType,
	    stage,
	    ScaleLevel,
	    ChildDirection,
	    RootDirection
	    };

	return RenderPrimitive(Primitive, Context);
	}

    /**********************************************************************
	Calculate scaling and spacing.

	Preserve the transformation rules used by subtype 23,
	including the unscaled final construction at stage 7.
    **********************************************************************/

    const bool ConstantSpacing = (Params.ReductionFactor < 0.0);
    const double factor = std::abs(Params.ReductionFactor);
    const double scale = (stage == 7) ? 1.0 : 1.0 / factor;
    const double DD = ConstantSpacing ? Params.ChildSpacing : Params.ChildSpacing / pow(factor, stage - 1);
    const double offset = size * 0.5 * DD * scale;
    const double centralSize = size * scale;
    const double childSize = size * Params.ChildScale * scale;

    /**********************************************************************
	Process the central object.

	0 - Omit
	1 - Solid primitive
	2 - Recursive copy
    **********************************************************************/

    if (Params.CentralObjectType != 0)
	{
	switch (Params.CentralObjectRule)
	    {
	    case 1:
		{
		const GenericMengerPrimitive Primitive =
		    {
		    x, y, z, centralSize,
		    Params.CentralObjectType,
		    stage,
		    ScaleLevel,
		    ChildDirection,
		    RootDirection
		    };

		if (!RenderPrimitive(Primitive, Context))
		    return false;

		break;
		}

		case 2:
		{
		if (!GenerateGenericMengerRecursive(x, y, z, centralSize, stage - 1, Params.CentralObjectType, ScaleLevel, ChildDirection, RootDirection, Params, Directions, DirectionCount, RenderPrimitive, Context))
		    return false;

		break;
		}
	    }
	}

    /**********************************************************************
	Generate surrounding recursive children.

	RootDirection is set once only:
	- at the first child branch from the root
	- then preserved for all descendants in that branch
    **********************************************************************/

    for (int i = 0; i < DirectionCount; i++)
	{
	const double childX = x + Directions[i].x * offset;
	const double childY = y + Directions[i].y * offset;
	const double childZ = z + Directions[i].z * offset;

	const int childRootDirection = (RootDirection >= 0) ? RootDirection : i;

	if (!GenerateGenericMengerRecursive(
	    childX, childY, childZ,
	    childSize,
	    stage - 1,
	    Params.ChildObjectType,
	    ScaleLevel + 1,
	    i,
	    childRootDirection,
	    Params,
	    Directions,
	    DirectionCount,
	    RenderPrimitive,
	    Context))
	    return false;
	}

    return true;
    }

/**************************************************************************
    ValidateGenericMengerParams()

    Validate the mathematical construction parameters.

    Return a descriptive error message for the first invalid
    parameter, or nullptr if all parameters are valid.

    Prevent expanding recursive constructions and invalid
    floating-point scaling and spacing values.

    Shared by geometry generation and primitive counting.
**************************************************************************/

const char *ValidateGenericMengerParams(const GenericMengerParams& Params)
    {
    if (Params.RecursionDepth < 0 || Params.RecursionDepth > 8)
	return "Recursion Depth must be between 0 and 8.";

    if (Params.CentralObjectType < 0 || Params.CentralObjectType > 8)
	return "Central Object Type must be between 0 and 8.";

    if (Params.ChildObjectType < 1 || Params.ChildObjectType > 8)
	return "Child Object Type must be between 1 and 8.";

    if (Params.ChildArrangement < 0 || Params.ChildArrangement > 12)
	return "Child Arrangement must be between 0 and 12.";

    if (Params.CentralObjectRule < 0 || Params.CentralObjectRule > 2)
	return "Central Object Rule must be between 0 and 2.";

    if (Params.ColourMode < 0 || Params.ColourMode > 4)
	return "Colour Mode must be between 0 and 4.";

    if (!std::isfinite(Params.ChildScale) || Params.ChildScale <= 0.0)
	return "Child Scale must be finite and greater than zero.";

    if (!std::isfinite(Params.ReductionFactor) || std::abs(Params.ReductionFactor) < 1.0)
	return "Reduction Factor magnitude must be finite and at least 1.0.\n\n"
	"Positive = Bourke spacing.\n"
	"Negative = Constant relative spacing.";

    const double factor = std::abs(Params.ReductionFactor);

    if (!std::isfinite(Params.ChildSpacing) || Params.ChildSpacing <= 0.0)
	return "Child Spacing must be finite and greater than zero.";

    if (Params.ChildScale > factor)
	return "Child Scale must not exceed Reduction Factor.\n\n"
	"This would cause recursive objects to increase in size.";

    if (Params.RecursionDepth >= 7 && Params.ChildScale > 1.0)
	return "At Recursion Depth 7 or higher, Child Scale must not exceed 1.0.\n\n"
	"Construction stage 7 does not apply the Reduction Factor.";

    return nullptr;
    }

/**************************************************************************
    GenerateGenericMenger()

    Validate the construction parameters, build the child direction
    table and commence recursive geometry generation.

    Geometry is emitted through the supplied rendering callback.
    No geometry arrays or ManpWIN global variables are required.
**************************************************************************/

bool GenerateGenericMenger(const GenericMengerParams& Params, GenericMengerRenderFn RenderPrimitive, void* Context)
    {
    if (RenderPrimitive == nullptr)
	return false;

    if (ValidateGenericMengerParams(Params) != nullptr)
	return false;

    GenericMengerDirection Directions[MAX_GENERIC_MENGER_DIRECTIONS];

    const int DirectionCount = GetGenericMengerDirections(Params.ChildArrangement, Directions, Params.CentralObjectType);

    if (DirectionCount <= 0)
	return false;

    return GenerateGenericMengerRecursive(0.0, 0.0, 0.0, 1.0, Params.RecursionDepth, Params.ChildObjectType, 0, 
	-1,     // ChildDirection
	-1,     // RootDirection
	Params, Directions, DirectionCount, RenderPrimitive, Context);
    }

/**************************************************************************
    CountGenericMengerPrimitives()

    Calculate the number of primitives generated by the selected
    recursive construction without generating any geometry.

    Used for progress reporting and construction safety limits.

    Return false if the construction parameters are invalid.
**************************************************************************/

bool CountGenericMengerPrimitives(const GenericMengerParams& Params, size_t& Count)
    {
    Count = 0;

    if (ValidateGenericMengerParams(Params) != nullptr)
	return false;

    GenericMengerDirection Directions[MAX_GENERIC_MENGER_DIRECTIONS];

    const int DirectionCount = GetGenericMengerDirections(Params.ChildArrangement, Directions, Params.CentralObjectType);

    if (DirectionCount <= 0)
	return false;

    // Stage zero contains one terminal primitive.
    Count = 1;

    for (int stage = 1; stage <= Params.RecursionDepth; stage++)
	{
	size_t CentralCount = 0;

	if (Params.CentralObjectType != 0)
	    {
	    switch (Params.CentralObjectRule)
		{
		case 1:
		    CentralCount = 1;
		    break;

		case 2:
		    CentralCount = Count;
		    break;
		}
	    }

	Count = DirectionCount * Count + CentralCount;
	}

    return true;
    }

