/**************************************************************************
    MengerSponge.cpp - Menger Sponge 3D Fractal

    Generate the cubes forming a Menger sponge.

    At each recursion level, a cube is divided into a 3 x 3 x 3
    arrangement of smaller cubes. The centre cube and the six
    face-centre cubes are removed, leaving 20 cubes.

    The generated geometry will eventually be passed to ManpWIN's
    existing 3D projection, rotation and rendering infrastructure.

    Written in Microsoft Visual C++ for ManpWIN.
**************************************************************************/

#include <vector>
#include <cmath>
#include <limits>
#include <cfloat>
#include <stdio.h>
#include <windows.h>
#include "OtherFunctions.h"
#include "Manp.h"
#include "Matrix.h"	// Existing ManpWIN 3D transformations
#include "Plot.h"	// Existing line and pixel plotting
#include "resource.h"
#include "Preview.h"
#include "MengerGeometry.h"
#include "GenericMenger.h"

extern	int	user_data(HWND);

/**************************************************************************
    Menger Sponge interactive preview settings.

    PREVIEWSCALE controls the magnification of cached 3D geometry
    within the preview window.

    Shared by cube, sphere and future polyhedral preview renderers.

    Increase to enlarge the preview; decrease to leave more margin.
    Larger values may cause clipping at some rotation angles.
**************************************************************************/

#define PREVIEWSCALE 0.55

/**************************************************************************
    MengerCube

    One cube in the generated sponge.

    Coordinates specify the centre in 3D world space.
    Size is the length of one edge.
**************************************************************************/

struct MengerCube
    {
    double x;
    double y;
    double z;
    double size;
    int ConstructionStage = -1;
    int ObjectType = 1;			// 1 = Cube, 3-8=Polyhedral primitives
    int RotationAxis = -1;
    double RotationAngle = 0.0;
    double RodWidth = 0.0;
    double RodDX = 0.0;
    double RodDY = 0.0;
    double RodDZ = 0.0;
    };

struct MengerBox
    {
    double x;
    double y;
    double z;
    double sizeX;
    double sizeY;
    double sizeZ;
    int ConstructionStage = -1;
    int RotationAxis = -1;
    double RotationAngle = 0.0;
    double RodWidth = 0.0;
    double RodDX = 0.0;
    double RodDY = 0.0;
    double RodDZ = 0.0;
    };

/**************************************************************************
    RotateMengerPrimitiveVertex()

    Rotate a vertex around its primitive centre and local face normal.
    The rotation angle is expressed in radians.
    Existing primitives with no rotation remain unchanged.
**************************************************************************/

static void RotateMengerPrimitiveVertex(double& x, double& y, double& z, double cx, double cy, double cz, int RotationAxis, double RotationAngle)
    {
    if (RotationAxis < 0 || RotationAxis > 5 || RotationAngle == 0.0)
	return;

    const double px = x - cx;
    const double py = y - cy;
    const double pz = z - cz;

    const double c = cos(RotationAngle);
    const double s = sin(RotationAngle) * ((RotationAxis & 1) ? -1.0 : 1.0);

    switch (RotationAxis / 2)
	{
	case 0:
	    y = cy + py * c - pz * s;
	    z = cz + py * s + pz * c;
	    break;

	case 1:
	    x = cx + px * c + pz * s;
	    z = cz - px * s + pz * c;
	    break;

	case 2:
	    x = cx + px * c - py * s;
	    y = cy + px * s + py * c;
	    break;
	}
    }

/**************************************************************************
    GenerateGalenaPrimitive()

    Galena Edge Crystal - subtype 14.

    Retain the parent cube at every recursion level.
    Generate six partially embedded, half-sized children.

    Colour modes:
	0 = Normal palette
	1 = Original remaining depth
	2 = Immediate child direction
	3 = Root branch direction
	4 = Level from the root
**************************************************************************/

template <typename RenderFn>
static bool GenerateGalenaPrimitive(double x, double y, double z, double size, int depth, RenderFn& RenderCube, int ColourMode = 1, int Level = 0, int ConstructionColour = 0)
    {
    int Colour = depth;

    switch (ColourMode)
	{
	case 2:
	case 3:
	    Colour = ConstructionColour;
	    break;

	case 4:
	    Colour = Level;
	    break;
	}

    const MengerCube parent = { x, y, z, size, Colour };

    if (!RenderCube(parent))
	return false;

    if (depth <= 0)
	return true;

    static const int directions[6][3] =
	{
	{-1, 0, 0},
	{ 1, 0, 0},
	{ 0,-1, 0},
	{ 0, 1, 0},
	{ 0, 0,-1},
	{ 0, 0, 1}
	};

    const double childSize = size * 0.5;
    const double offset = size * 0.5;

    for (int i = 0; i < 6; i++)
	{
	const double childX = x + directions[i][0] * offset;
	const double childY = y + directions[i][1] * offset;
	const double childZ = z + directions[i][2] * offset;

	int ChildColour = ConstructionColour;

	if (ColourMode == 2 || (ColourMode == 3 && Level == 0))
	    ChildColour = i + 1;

	if (!GenerateGalenaPrimitive(childX, childY, childZ, childSize, depth - 1, RenderCube, ColourMode, Level + 1, ChildColour))
	    return false;
	}

    return true;
    }

/**************************************************************************
    GenerateBourkeSphereCubePrimitive()

    Combined Spheres and Cubes Octahedron - subtype 18.

    Preserve the original central object selection, scaling
    and six-axis recursive construction.

    Colour modes:
	0 = Normal palette
	1 = Original scale level
	2 = Immediate child direction
	3 = Root branch direction
	4 = Construction stage
**************************************************************************/

template <typename CubeFn, typename SphereFn>
static bool GenerateBourkeSphereCubePrimitive(double x, double y, double z, double size, int stage, CubeFn& RenderCube, SphereFn& RenderSphere, int ScaleLevel = 0, int ColourMode = 1, int ChildDirection = 0, int RootDirection = 0)
    {
    const double FACTOR = 1.5;
    const double scale = 1.0 / FACTOR;

    static const int directions[6][3] =
	{
	{ 1, 0, 0},
	{-1, 0, 0},
	{ 0, 1, 0},
	{ 0,-1, 0},
	{ 0, 0, 1},
	{ 0, 0,-1}
	};

    if (stage < 0 || stage > 7)
	return false;

    int Colour = ScaleLevel;

    switch (ColourMode)
	{
	case 2:
	    Colour = ChildDirection;
	    break;

	case 3:
	    Colour = RootDirection;
	    break;

	case 4:
	    Colour = stage;
	    break;
	}

    // Render the terminal cube.
    if (stage == 0)
	{
	const MengerCube cube = { x, y, z, size, Colour };

	return RenderCube(cube);
	}

    double stageScale = 1.0;

    for (int i = 0; i < stage; i++)
	stageScale *= scale;

    const double offset = size * 0.5 * stageScale;

    // Select the central object.
    if (stage == 1)
	{
	const MengerCube cube = { x, y, z, size * scale, Colour };

	if (!RenderCube(cube))
	    return false;
	}
    else if (stage == 2)
	{
	// No central object.
	}
    else if (stage == 3)
	{
	const double radius = size * 0.5 * stageScale;

	if (!RenderSphere(x, y, z, radius, Colour))
	    return false;
	}
    else
	{
	const double centralSize = size * scale;

	if (!GenerateBourkeSphereCubePrimitive(x, y, z, centralSize, stage - 1, RenderCube, RenderSphere, ScaleLevel, ColourMode, ChildDirection, RootDirection))
	    return false;
	}

    // Generate six surrounding constructions.
    const double childSize = size * 0.5 * scale;

    for (int i = 0; i < 6; i++)
	{
	const double childX = x + directions[i][0] * offset;
	const double childY = y + directions[i][1] * offset;
	const double childZ = z + directions[i][2] * offset;

	const int ChildRoot = (RootDirection == 0) ? i + 1 : RootDirection;

	if (!GenerateBourkeSphereCubePrimitive(childX, childY, childZ, childSize, stage - 1, RenderCube, RenderSphere, ScaleLevel + 1, ColourMode, i + 1, ChildRoot))
	    return false;
	}

    return true;
    }

/**************************************************************************
    GenerateBourkeSphereCube20()

    Mixed sphere and cube construction - subtype 20.

    Stage 0:
	One cube.

    Stages 1-3:
	Central sphere and six surrounding recursive copies.

    Stages 4-7:
	Central recursive copy and six surrounding copies.

    Preserve the original geometry and scale-level colouring.
    Additional colours identify child direction, root branch
    and construction stage.
**************************************************************************/

template <typename CubeFn, typename SphereFn>
static bool GenerateBourkeSphereCube20(double x, double y, double z, double size, int stage, CubeFn& RenderCube, SphereFn& RenderSphere, int ScaleLevel = 0, int ColourMode = 1, int ChildDirection = 0, int RootDirection = 0)
    {
    const double FACTOR = 1.5;
    const double scale = 1.0 / FACTOR;

    static const int directions[6][3] =
	{
	{ 1, 0, 0},
	{-1, 0, 0},
	{ 0, 1, 0},
	{ 0,-1, 0},
	{ 0, 0, 1},
	{ 0, 0,-1}
	};

    if (stage < 0 || stage > 7)
	return false;

    int Colour = ScaleLevel;

    switch (ColourMode)
	{
	case 2:
	    Colour = ChildDirection;
	    break;

	case 3:
	    Colour = RootDirection;
	    break;

	case 4:
	    Colour = stage;
	    break;
	}

    // Render the terminal cube.
    if (stage == 0)
	{
	const MengerCube cube = { x, y, z, size, Colour };

	return RenderCube(cube);
	}

    double stageScale = 1.0;

    for (int i = 0; i < stage; i++)
	stageScale *= scale;

    const double offset = size * 0.5 * stageScale;

    // Render the central sphere or recursive construction.
    if (stage <= 3)
	{
	const double sphereScale = 1.0;
	const double radius = size * 0.5 * stageScale * sphereScale;

	if (!RenderSphere(x, y, z, radius, Colour))
	    return false;
	}
    else
	{
	const double centralSize = size * scale;

	if (!GenerateBourkeSphereCube20(x, y, z, centralSize, stage - 1, RenderCube, RenderSphere, ScaleLevel, ColourMode, ChildDirection, RootDirection))
	    return false;
	}

    // Generate six surrounding constructions.
    const double childSize = size * 0.5 * scale;

    for (int i = 0; i < 6; i++)
	{
	const double childX = x + directions[i][0] * offset;
	const double childY = y + directions[i][1] * offset;
	const double childZ = z + directions[i][2] * offset;

	const int ChildRoot = (RootDirection == 0) ? i + 1 : RootDirection;

	if (!GenerateBourkeSphereCube20(childX, childY, childZ, childSize, stage - 1, RenderCube, RenderSphere, ScaleLevel + 1, ColourMode, i + 1, ChildRoot))
	    return false;
	}

    return true;
    }

/**************************************************************************
    GenerateBourkeCubeOnly21()

    Recursive Cubic Cross Construction - subtype 21.

    Retain central solid cubes at stages 1 and 2.
    Omit the central object at stage 3.
    Retain central recursive constructions at stages 4 onwards.

    Colour modes:
	0 = Normal palette
	1 = Original scale level
	2 = Immediate child direction
	3 = Root branch direction
	4 = Construction stage
**************************************************************************/

template <typename CubeFn>
static bool GenerateBourkeCubeOnly21(double x, double y, double z, double size, int stage, double factor, double axisSpacing, CubeFn& RenderCube, int ScaleLevel = 0, int ColourMode = 1, int ChildDirection = 0, int RootDirection = 0)
    {
    if (stage < 0 || stage > 7 || factor <= 0.0)
	return false;

    int Colour = ScaleLevel;

    switch (ColourMode)
	{
	case 2:
	    Colour = ChildDirection;
	    break;

	case 3:
	    Colour = RootDirection;
	    break;

	case 4:
	    Colour = stage;
	    break;
	}

    // Render the terminal cube.
    if (stage == 0)
	{
	const MengerCube cube = { x, y, z, size, Colour };

	return RenderCube(cube);
	}

    // Calculate the current construction scale.
    const double scale = 1.0 / factor;

    double stageScale = 1.0;

    for (int i = 0; i < stage; i++)
	stageScale *= scale;

    const double offset = size * 0.5 * stageScale * axisSpacing;

    // Retain central solid cubes at stages 1 and 2.
    if (stage <= 2)
	{
	const double centralSize = size * stageScale;
	const MengerCube centralCube = { x, y, z, centralSize, Colour };

	if (!RenderCube(centralCube))
	    return false;
	}
    else if (stage >= 4)
	{
	const double centralSize = size * scale;

	if (!GenerateBourkeCubeOnly21(x, y, z, centralSize, stage - 1, factor, axisSpacing, RenderCube, ScaleLevel, ColourMode, ChildDirection, RootDirection))
	    return false;
	}

    // Generate six surrounding recursive constructions.
    static const int directions[6][3] =
	{
	{ 1, 0, 0},
	{-1, 0, 0},
	{ 0, 1, 0},
	{ 0,-1, 0},
	{ 0, 0, 1},
	{ 0, 0,-1}
	};

    const double childSize = size * 0.5 * scale;

    for (int i = 0; i < 6; i++)
	{
	const double childX = x + directions[i][0] * offset;
	const double childY = y + directions[i][1] * offset;
	const double childZ = z + directions[i][2] * offset;

	const int ChildRoot = (RootDirection == 0) ? i + 1 : RootDirection;

	if (!GenerateBourkeCubeOnly21(childX, childY, childZ, childSize, stage - 1, factor, axisSpacing, RenderCube, ScaleLevel + 1, ColourMode, i + 1, ChildRoot))
	    return false;
	}

    return true;
    }

/**************************************************************************
    GenerateBourkeCubic23()

    Bourke Recursive Cubic Construction - subtype 23.

    Faithful translation of Paul Bourke's scene.pov construction.

    Retain a central recursive copy and six surrounding
    half-sized copies at every non-terminal stage.

    Preserve the special unscaled union at stage 7.

    Colour modes:
	0 = Normal palette
	1 = Original scale level
	2 = Immediate child direction
	3 = First surrounding branch direction
	4 = Second surrounding branch direction
	    (first direction when only one exists)
**************************************************************************/

template <typename CubeFn>
static bool GenerateBourkeCubic23(double x, double y, double z, double size, int stage, double factor, double axisSpacing, CubeFn& RenderCube, int ScaleLevel = 0, int ColourMode = 1, int ChildDirection = 0, int RootDirection = 0, int SecondDirection = 0)
    {
    if (stage < 0 || stage > 7 || factor <= 0.0 || axisSpacing <= 0.0)
	return false;

    // Stage 0: Original box1.
    if (stage == 0)
	{
	int Colour = ScaleLevel;

	switch (ColourMode)
	    {
	    case 2:
		Colour = ChildDirection;
		break;

	    case 3:
		Colour = RootDirection;
		break;

	    case 4:
		Colour = SecondDirection;
		break;
	    }

	const MengerCube cube = { x, y, z, size, Colour };

	return RenderCube(cube);
	}

    // Calculate the union scaling.
    // Paul omitted this scaling for box8.
    const double scale = (stage == 7) ? 1.0 : 1.0 / factor;

    // DD is divided by FACTOR before each successive stage.
    const double DD = axisSpacing / pow(factor, stage - 1);

    const double offset = size * 0.5 * DD * scale;

    // Retain the complete previous-stage construction at the centre.
    const double centralSize = size * scale;

    if (!GenerateBourkeCubic23(x, y, z, centralSize, stage - 1, factor, axisSpacing, RenderCube, ScaleLevel, ColourMode, ChildDirection, RootDirection, SecondDirection))
	return false;

    // Six surrounding half-sized copies.
    static const int directions[6][3] =
	{
	{ 1, 0, 0},
	{-1, 0, 0},
	{ 0, 1, 0},
	{ 0,-1, 0},
	{ 0, 0, 1},
	{ 0, 0,-1}
	};

    const double childSize = size * 0.5 * scale;

    for (int i = 0; i < 6; i++)
	{
	const double childX = x + directions[i][0] * offset;
	const double childY = y + directions[i][1] * offset;
	const double childZ = z + directions[i][2] * offset;

	const int ChildRoot = (RootDirection == 0) ? i + 1 : RootDirection;

	const int ChildSecond = (ScaleLevel <= 1) ? i + 1 : SecondDirection;

	if (!GenerateBourkeCubic23(childX, childY, childZ, childSize, stage - 1, factor, axisSpacing, RenderCube, ScaleLevel + 1, ColourMode, i + 1, ChildRoot, ChildSecond))
	    return false;
	}

    return true;
    }

/**************************************************************************
    GenerateBourkeCubeOnly22()

    Recursive Open-Centre Cubic - subtype 22.

    Omit stage-2 solid cubes and inward-facing stage-1 cubes.
    Preserve every recursive child and the original geometry.

    Colour modes:
	0 = Normal palette
	1 = Original scale level
	2 = Immediate child direction
	3 = Root branch direction
	4 = Construction stage
**************************************************************************/

template <typename CubeFn>
static bool GenerateBourkeCubeOnly22(double x, double y, double z, double size, int stage, double factor, double axisSpacing, CubeFn& RenderCube, int ParentDirection = -1, bool InwardCube = false, int ScaleLevel = 0, int ColourMode = 1, int ChildDirection = 0, int RootDirection = 0)
    {
    if (stage < 0 || stage > 7 || factor <= 0.0)
	return false;

    int Colour = ScaleLevel;

    switch (ColourMode)
	{
	case 2:
	    Colour = ChildDirection;
	    break;

	case 3:
	    Colour = RootDirection;
	    break;

	case 4:
	    Colour = stage;
	    break;
	}

    // Render the terminal cube.
    if (stage == 0)
	{
	const MengerCube cube = { x, y, z, size, Colour };

	return RenderCube(cube);
	}

    const double scale = 1.0 / factor;
    double stageScale = 1.0;

    for (int i = 0; i < stage; i++)
	stageScale *= scale;

    const double offset = size * 0.5 * stageScale * axisSpacing;

    // Retain only outward and transverse stage-1 solid cubes.
    // Omit stage-2 and inward-facing stage-1 solid cubes.
    // The omission never suppresses recursive children.
    if (stage == 1 && !InwardCube)
	{
	const MengerCube centralCube = { x, y, z, size * stageScale, Colour };

	if (!RenderCube(centralCube))
	    return false;
	}
    else if (stage >= 4)
	{
	const double centralSize = size * scale;

	if (!GenerateBourkeCubeOnly22(x, y, z, centralSize, stage - 1, factor, axisSpacing, RenderCube, -1, false, ScaleLevel, ColourMode, ChildDirection, RootDirection))
	    return false;
	}

    static const int directions[6][3] =
	{
	{ 1, 0, 0},
	{-1, 0, 0},
	{ 0, 1, 0},
	{ 0,-1, 0},
	{ 0, 0, 1},
	{ 0, 0,-1}
	};

    const double childSize = size * 0.5 * scale;

    for (int i = 0; i < 6; i++)
	{
	const double childX = x + directions[i][0] * offset;
	const double childY = y + directions[i][1] * offset;
	const double childZ = z + directions[i][2] * offset;

	const bool Inward = (stage == 2 && ParentDirection >= 0 && i == (ParentDirection ^ 1));

	const int ChildRoot = (RootDirection == 0) ? i + 1 : RootDirection;

	if (!GenerateBourkeCubeOnly22(childX, childY, childZ, childSize, stage - 1, factor, axisSpacing, RenderCube, i, Inward, ScaleLevel + 1, ColourMode, i + 1, ChildRoot))
	    return false;
	}

    return true;
    }

/**************************************************************************
    RenderOpenCentrePrimitive22()

    Renders the successful primitive for subtype 22:

    - six planar crosses
    - each cross has five cubes
    - the six crosses are arranged around an empty centre
    - total cubes = 30

    This routine is NON-recursive.
**************************************************************************/

template <typename CubeFn>
static bool RenderOpenCentrePrimitive22(
    double x, double y, double z,
    double size,
    double axisSpacing,
    CubeFn& RenderCube)
    {
    /**********************************************************************
	Six cross centres:
	    +X, -X, +Y, -Y, +Z, -Z

	axisSpacing is expressed in cube-size units.
	The successful primitive used a spacing of 2.0.
    **********************************************************************/

    static const int directions[6][3] =
	{
	{ 1, 0, 0 },
	{-1, 0, 0 },
	{ 0, 1, 0 },
	{ 0,-1, 0 },
	{ 0, 0, 1 },
	{ 0, 0,-1 }
	};

    for (int i = 0; i < 6; i++)
	{
	const int axis = i / 2;

	double centre[3] = { x, y, z };
	centre[axis] += directions[i][axis] * axisSpacing * size;

	/******************************************************************
	    Central cube of this cross.
	******************************************************************/

	const MengerCube centralCube =
	    {
	    centre[0], centre[1], centre[2], size
	    };

	if (!RenderCube(centralCube))
	    return false;

	/******************************************************************
	    Four arm cubes in the plane perpendicular to axis.
	******************************************************************/

	for (int j = 0; j < 3; j++)
	    {
	    if (j == axis)
		continue;

	    for (int sign = -1; sign <= 1; sign += 2)
		{
		double arm[3] =
		    {
		    centre[0], centre[1], centre[2]
		    };

		arm[j] += sign * size;

		const MengerCube armCube =
		    {
		    arm[0], arm[1], arm[2], size
		    };

		if (!RenderCube(armCube))
		    return false;
		}
	    }
	}

    return true;
    }

/**************************************************************************
    RenderStaircaseCube22()

    Apply the existing subtype 21 hierarchical cubic construction
    to each cube of the six-cross framework.

    Reuse the established subtype 21 geometry and scaling rules.
    Preserve the original framework cube as the foundation.
**************************************************************************/

template <typename CubeFn>
static bool RenderStaircaseCube22(double x, double y, double z, double size, int depth, double factor, CubeFn& RenderCube)
    {
    const MengerCube parent = { x, y, z, size };

    if (!RenderCube(parent))
	return false;

    if (depth <= 0)
	return true;

    const double detailSpacing = 2.0;
    const double detailSize = size * pow(factor, depth);

    return GenerateBourkeCubeOnly21(x, y, z, detailSize, depth, factor, detailSpacing, RenderCube);
    }

/**************************************************************************
    GenerateOpenCentreRecursive22()

    Subtype 22.

    Apply the successful subtype 21 hierarchical arrangement to the
    whole six-cross primitive, not to each individual cube.

    Stage 0:
	Render one six-cross primitive.

    Stages 1-2:
	Render one smaller central six-cross primitive and six
	surrounding recursive copies.

    Stage 3:
	Omit the central primitive to preserve the major cavity.

    Stages 4-6:
	Render one complete previous-stage construction in the centre,
	plus six surrounding recursive copies.

    This preserves the six touching crosses while reusing the
    successful subtype 21 scaling and hierarchy.
**************************************************************************/

template <typename CubeFn>
static bool GenerateOpenCentreRecursive22(double x, double y, double z, double size, int stage, double factor, double axisSpacing, CubeFn& RenderCube)
    {
    if (stage < 0 || stage > 7 || factor <= 0.0 || axisSpacing <= 0.0)
	return false;

    const double primitiveSpacing = 2.0;

    if (stage == 0)
	return RenderOpenCentrePrimitive22(x, y, z, size, primitiveSpacing, RenderCube);

    const double scale = 1.0 / factor;
    double stageScale = 1.0;

    for (int i = 0; i < stage; i++)
	stageScale *= scale;

    const double offset = size * 0.5 * stageScale * axisSpacing;

    if (stage <= 2)
	{
	const double centralSize = size * stageScale;

	if (!RenderOpenCentrePrimitive22(x, y, z, centralSize, primitiveSpacing, RenderCube))
	    return false;
	}
    if (stage == 1 || stage >= 4) 
	{
	const double centralSize = size * scale;

	if (!GenerateOpenCentreRecursive22(x, y, z, centralSize, stage - 1, factor, axisSpacing, RenderCube))
	    return false;
	}

    static const int directions[6][3] =
	{
	{ 1, 0, 0 },
	{-1, 0, 0 },
	{ 0, 1, 0 },
	{ 0,-1, 0 },
	{ 0, 0, 1 },
	{ 0, 0,-1 }
	};

    const double childSize = size * 0.5 * scale;

    for (int i = 0; i < 6; i++)
	{
	const double childX = x + directions[i][0] * offset;
	const double childY = y + directions[i][1] * offset;
	const double childZ = z + directions[i][2] * offset;

	if (!GenerateOpenCentreRecursive22(childX, childY, childZ, childSize, stage - 1, factor, axisSpacing, RenderCube))
	    return false;
	}

    return true;
    }

/**************************************************************************
    GenerateTetrahedralSphereTree()

    Tetrahedral Octahedral Sphere Sponge - subtype 17.

    Retain the parent sphere, generate four recursive
    tetrahedral children and six supplementary edge spheres.

    Preserve the original geometry and legacy colouring.
**************************************************************************/

template <typename RenderFn>
static bool GenerateTetrahedralSphereTree(double x, double y, double z, double size, int depth, RenderFn& RenderSphere, int ColourMode = 1, int Level = 0, int ConstructionColour = 0)
    {
    const double radius = size * sqrt(6.0) / 12.0;

    int Colour = depth;

    switch (ColourMode)
	{
	case 2:
	case 3:
	    Colour = ConstructionColour;
	    break;

	case 4:
	    Colour = Level;
	    break;
	}

    if (!RenderSphere(x, y, z, radius, Colour))
	return false;

    if (depth <= 0)
	return true;

    // Tetrahedral child directions.
    static const int tetraDirections[4][3] =
	{
	{ 1, 1, 1},
	{ 1,-1,-1},
	{-1, 1,-1},
	{-1,-1, 1}
	};

    const double childSize = size * 0.5;
    const double offset = radius * 1.25 / sqrt(3.0);

    // Six supplementary non-recursive edge spheres.
    static const int edgeDirections[6][3] =
	{
	{ 1, 0, 0},
	{-1, 0, 0},
	{ 0, 1, 0},
	{ 0,-1, 0},
	{ 0, 0, 1},
	{ 0, 0,-1}
	};

    const double edgeRadius = radius * 0.25;
    const double edgeOffset = radius * 1.10;

    for (int i = 0; i < 6; i++)
	{
	const double edgeX = x + edgeDirections[i][0] * edgeOffset;
	const double edgeY = y + edgeDirections[i][1] * edgeOffset;
	const double edgeZ = z + edgeDirections[i][2] * edgeOffset;

	int EdgeColour = (depth >= 2) ? depth - 2 : 11;

	switch (ColourMode)
	    {
	    case 2:
		EdgeColour = i + 5;
		break;

	    case 3:
		EdgeColour = (Level == 0) ? i + 5 : ConstructionColour;
		break;

	    case 4:
		EdgeColour = Level + 2;
		break;
	    }

	if (!RenderSphere(edgeX, edgeY, edgeZ, edgeRadius, EdgeColour))
	    return false;
	}

    // Four recursive tetrahedral children.
    for (int i = 0; i < 4; i++)
	{
	const double childX = x + tetraDirections[i][0] * offset;
	const double childY = y + tetraDirections[i][1] * offset;
	const double childZ = z + tetraDirections[i][2] * offset;

	int ChildColour = ConstructionColour;

	if (ColourMode == 2 || (ColourMode == 3 && Level == 0))
	    ChildColour = i + 1;

	if (!GenerateTetrahedralSphereTree(childX, childY, childZ, childSize, depth - 1, RenderSphere, ColourMode, Level + 1, ChildColour))
	    return false;
	}

    return true;
    }

/**************************************************************************
    GenerateSpherePrimitive()

    Spherical Octahedral Sponge - subtype 16.

    Retain the parent sphere and recursively generate six
    half-sized children along the Cartesian axes.

    Support construction colouring by direction, root branch
    and recursion level.
**************************************************************************/

template <typename RenderFn>
static bool GenerateSpherePrimitive(double x, double y, double z, double size, int depth, RenderFn& RenderSphere, int ColourMode = 1, int Level = 0, int ConstructionColour = 0)
    {
    int Colour = depth;

    switch (ColourMode)
	{
	case 2:
	case 3:
	    Colour = ConstructionColour;
	    break;

	case 4:
	    Colour = Level;
	    break;
	}

    const MengerCube parent = { x, y, z, size, Colour };

    if (!RenderSphere(parent))
	return false;

    if (depth <= 0)
	return true;

    static const int directions[6][3] =
	{
	{ 1, 0, 0},
	{-1, 0, 0},
	{ 0, 1, 0},
	{ 0,-1, 0},
	{ 0, 0, 1},
	{ 0, 0,-1}
	};

    const double radius = size * sqrt(6.0) / 12.0;
    const double childSize = size * 0.5;
    const double offset = radius * 1.25;

    for (int i = 0; i < 6; i++)
	{
	const double childX = x + directions[i][0] * offset;
	const double childY = y + directions[i][1] * offset;
	const double childZ = z + directions[i][2] * offset;

	int ChildColour = ConstructionColour;

	if (ColourMode == 2 || (ColourMode == 3 && Level == 0))
	    ChildColour = i + 1;

	if (!GenerateSpherePrimitive(childX, childY, childZ, childSize, depth - 1, RenderSphere, ColourMode, Level + 1, ChildColour))
	    return false;
	}

    return true;
    }

/**************************************************************************
    RenderOrthogonalSphereCell()

    Render one non-recursive orthogonal sphere primitive:

	- one parent sphere at the current centre
	- six half-sized child spheres on the +/- X, Y and Z axes

    This reuses the same local arrangement as the experimental
    orthogonal sphere growth, but does NOT recurse by itself.

    That allows us to place this primitive on a different
    higher-level scaffold, such as a tetrahedron.
**************************************************************************/

template <typename RenderFn>
static bool RenderOrthogonalSphereCell(double x, double y, double z, double size, RenderFn& RenderSphere)
    {
    const MengerCube centre = { x, y, z, size };

    if (!RenderSphere(centre))
	return false;

    static const int directions[6][3] =
	{
	{ 1, 0, 0},
	{-1, 0, 0},
	{ 0, 1, 0},
	{ 0,-1, 0},
	{ 0, 0, 1},
	{ 0, 0,-1}
	};

    const double childSize = size * 0.5;

    // Match the existing orthogonal sphere primitive.
    const double radius = size * sqrt(6.0) / 12.0;
    const double offset = radius * 1.25;

    for (int i = 0; i < 6; i++)
	{
	const MengerCube child =
	    {
	    x + directions[i][0] * offset,
	    y + directions[i][1] * offset,
	    z + directions[i][2] * offset,
	    childSize
	    };

	if (!RenderSphere(child))
	    return false;
	}

    return true;
    }

/**************************************************************************
    GenerateTetrahedralSpherePrimitive()

    Generate a genuine tetrahedral recursion.

    At each node:
	- render one orthogonal sphere primitive cell
	- recurse to four half-sized children, one at each
	  tetrahedron vertex

    This gives us:
	- local octahedral / orthogonal structure
	- global tetrahedral structure

    In other words, this is the experiment we actually want.
**************************************************************************/

template <typename PrimitiveFn>
static bool GenerateTetrahedralSpherePrimitive(double x, double y, double z, double size, int depth, PrimitiveFn& RenderPrimitive)
    {
    if (!RenderPrimitive(x, y, z, size))
	return false;

    if (depth <= 0)
	return true;

    const double childSize = size * 0.5;

    for (int i = 0; i < 4; i++)
	{
	if (!GenerateTetrahedralSpherePrimitive(
	    x + tetraVertices[i][0] * childSize,
	    y + tetraVertices[i][1] * childSize,
	    z + tetraVertices[i][2] * childSize,
	    childSize, depth - 1, RenderPrimitive))
	    return false;
	}

    return true;
    }

/**************************************************************************
    SpherePrimitive19Entry

    One sphere in the experimental subtype 19 primitive.

    Position is measured relative to the central sphere radius.

    radiusScale = sphere radius / central sphere radius

    The first entry is the central sphere.
    The remaining six entries are its axial satellites.

    This table describes the primitive only, not its recursion.
**************************************************************************/

struct SpherePrimitive19Entry
    {
    double dx;
    double dy;
    double dz;
    double radiusScale;
    };

/**************************************************************************
    Candidate primitive for subtype 19.

    One central sphere and six satellites.

    Satellite radius = 0.5 * central radius.
    Satellite centre distance = 1.25 * central radius.

    The distance 1.25 preserves our previous experiment.
    Paul's box2 source uses a distance ratio of 1.0 instead.

    Keeping this as explicit data lets us test both hypotheses.
**************************************************************************/

static const double d = 1.0;  // Paul's sphere-centre offset

static const SpherePrimitive19Entry SpherePrimitive19[] =
    {
    {  0.00,  0.00,  0.00, 1.00 },

    {  d,     0.00,  0.00, 0.50 },
    { -d,     0.00,  0.00, 0.50 },

    {  0.00,  d,     0.00, 0.50 },
    {  0.00, -d,     0.00, 0.50 },

    {  0.00,  0.00,  d,    0.50 },
    {  0.00,  0.00, -d,    0.50 }
    };

static const int SpherePrimitive19Count = sizeof(SpherePrimitive19) / sizeof(SpherePrimitive19[0]);

/**************************************************************************
    RenderSpherePrimitive19()

    Render the complete candidate primitive.

    This function does NOT recurse.

    All seven spheres are rendered through the existing callback,
    preserving ManpWIN's lighting, Z-buffer and cancellation.
**************************************************************************/

template <typename SphereFn>
static bool RenderSpherePrimitive19(double x, double y, double z, double size, SphereFn& RenderSphere)
    {
    const double radius = size * sqrt(6.0) / 12.0;

    for (int i = 0; i < SpherePrimitive19Count; i++)
	{
	const SpherePrimitive19Entry& sphere =
	    SpherePrimitive19[i];

	const double sx = x + sphere.dx * radius;
	const double sy = y + sphere.dy * radius;
	const double sz = z + sphere.dz * radius;

	const double sr = sphere.radiusScale * radius;

	if (!RenderSphere(sx, sy, sz, sr))
	    return false;
	}

    return true;
    }

/******************************************************************************************
Simple 3D helpers for subtype 19.
These build a local coordinate frame so each child triad can be rotated into the correct
orientation instead of all triads sharing the same world alignment.
******************************************************************************************/

struct Vec3d
    {
    double x, y, z;

    Vec3d() : x(0.0), y(0.0), z(0.0) {}
    Vec3d(double X, double Y, double Z) : x(X), y(Y), z(Z) {}
    };

static Vec3d operator+(const Vec3d& a, const Vec3d& b)
    {
    return Vec3d(a.x + b.x, a.y + b.y, a.z + b.z);
    }

static Vec3d operator-(const Vec3d& a, const Vec3d& b)
    {
    return Vec3d(a.x - b.x, a.y - b.y, a.z - b.z);
    }

static Vec3d operator*(const Vec3d& a, double s)
    {
    return Vec3d(a.x * s, a.y * s, a.z * s);
    }

static Vec3d operator/(const Vec3d& a, double s)
    {
    return Vec3d(a.x / s, a.y / s, a.z / s);
    }

static double DotVec3d(const Vec3d& a, const Vec3d& b)
    {
    return a.x * b.x + a.y * b.y + a.z * b.z;
    }

static Vec3d CrossVec3d(const Vec3d& a, const Vec3d& b)
    {
    return Vec3d(
	a.y * b.z - a.z * b.y,
	a.z * b.x - a.x * b.z,
	a.x * b.y - a.y * b.x);
    }

static double LengthVec3d(const Vec3d& v)
    {
    return sqrt(DotVec3d(v, v));
    }

static Vec3d NormalizeVec3d(const Vec3d& v)
    {
    const double len = LengthVec3d(v);
    if (len <= 1.0e-12)
	return Vec3d(0.0, 0.0, 1.0);
    return v / len;
    }

/******************************************************************************************
Build an orthonormal basis from a normal vector.
N = outward axis of the triad
T,B = tangent basis in the plane perpendicular to N
******************************************************************************************/
static void BuildTriadBasis(const Vec3d& N, Vec3d& T, Vec3d& B)
    {
    Vec3d up;

    if (fabs(N.z) < 0.9)
	up = Vec3d(0.0, 0.0, 1.0);
    else
	up = Vec3d(0.0, 1.0, 0.0);

    T = NormalizeVec3d(CrossVec3d(up, N));
    B = NormalizeVec3d(CrossVec3d(N, T));
    }

/**************************************************************************
    GetMengerRodVertex()

    Calculate one of the eight corners of a rectangular connecting rod.
    The rod extends between two successive primitive centres.
**************************************************************************/

static void GetMengerRodVertex(double& x, double& y, double& z, double cx, double cy, double cz, double RodWidth, double RodDX, double RodDY, double RodDZ, int i)
    {
    const Vec3d Direction(RodDX, RodDY, RodDZ);
    const Vec3d N = NormalizeVec3d(Direction);

    Vec3d T, B;

    BuildTriadBasis(N, T, B);

    const double u = ((i & 1) ? 0.5 : -0.5) * RodWidth;
    const double v = ((i & 2) ? 0.5 : -0.5) * RodWidth;
    const double w = (i & 4) ? 0.5 : -0.5;

    const Vec3d Vertex = Vec3d(cx, cy, cz) + T * u + B * v + Direction * w;

    x = Vertex.x;
    y = Vertex.y;
    z = Vertex.z;
    }

/******************************************************************************************
Rotate a vector around an arbitrary axis using Rodrigues' rotation formula.
******************************************************************************************/
static Vec3d RotateAroundAxis(const Vec3d& v, const Vec3d& axis, double angleDegrees)
    {
    const double angleRadians = angleDegrees * 3.14159265358979323846 / 180.0;
    const double c = cos(angleRadians);
    const double s = sin(angleRadians);

    Vec3d n = NormalizeVec3d(axis);

    return v * c + CrossVec3d(n, v) * s + n * (DotVec3d(n, v) * (1.0 - c));
    }

/******************************************************************************************
Transform a local point (x,y,z) into world coordinates using the local triad basis.
******************************************************************************************/
static Vec3d LocalToWorld(const Vec3d& origin, const Vec3d& T, const Vec3d& B, const Vec3d& N, const Vec3d& local)
    {
    return origin + T * local.x + B * local.y + N * local.z;
    }

/******************************************************************************************
Build the three small-sphere centres for a single triad.

The triad is first aligned to the outward normal and then rolled around that normal by
ChildRoll degrees. This is the missing step needed to match Paul's orientation more closely.
******************************************************************************************/
static void BuildRolledTriad(const Vec3d& triadCentre, const Vec3d& outwardNormal, double triadRadius, double tetraSpacing, double childRollDegrees, Vec3d triadPoints[3])
    {
    Vec3d N = NormalizeVec3d(outwardNormal);
    Vec3d T, B;

    BuildTriadBasis(N, T, B);

    // Apply roll around the local outward axis
    T = RotateAroundAxis(T, N, childRollDegrees);
    B = RotateAroundAxis(B, N, childRollDegrees);

    // Distance from triad centre to each small sphere centre
    const double d = triadRadius * tetraSpacing;

    // Point-up equilateral triangle in local (T,B) plane.
    // This gives a sphere at the tip, not just on the sides.
    const Vec3d localTriad[3] =
	{
	Vec3d(0.0,                    d,   0.0),
	Vec3d(-0.8660254037844386 * d, -0.5 * d, 0.0),
	Vec3d(0.8660254037844386 * d, -0.5 * d, 0.0)
	};

    triadPoints[0] = LocalToWorld(triadCentre, T, B, N, localTriad[0]);
    triadPoints[1] = LocalToWorld(triadCentre, T, B, N, localTriad[1]);
    triadPoints[2] = LocalToWorld(triadCentre, T, B, N, localTriad[2]);
    }

/**************************************************************************
    Subtype 19 - Spherical triangular sponge geometry

    A triangle is defined by three directions from the centre
    of its host sphere.

    Each subdivision:
	- Renders one sphere at the triangle's spherical centre.
	- Divides the triangle into three corner triangles.
	- Recursively processes those three triangles.

    This is an experimental three-way triangular construction.
**************************************************************************/

struct SphereFacePoint19
    {
    double x, y, z;
    };

static SphereFacePoint19 NormalizeFacePoint19(const SphereFacePoint19& p)
    {
    const double length = sqrt(p.x * p.x + p.y * p.y + p.z * p.z);

    if (length <= 1.0e-12)
	return { 0.0, 0.0, 1.0 };

    return { p.x / length, p.y / length, p.z / length };
    }

static SphereFacePoint19 MidFacePoint19(const SphereFacePoint19& a, const SphereFacePoint19& b)
    {
    return NormalizeFacePoint19({ a.x + b.x, a.y + b.y, a.z + b.z });
    }

template <typename SphereFn>
static bool RenderTriangularFace19(double x, double y, double z, double hostRadius, const SphereFacePoint19& a, const SphereFacePoint19& b, const SphereFacePoint19& c, double smallRadius, int level, SphereFn& RenderSphere)
    {
    /**********************************************************************
	Find the spherical centre of this triangular region.
    **********************************************************************/

    const SphereFacePoint19 centre = NormalizeFacePoint19({ a.x + b.x + c.x, a.y + b.y + c.y, a.z + b.z + c.z });

    /**********************************************************************
	Place the small sphere against the host sphere.

	It overlaps the host slightly to maintain contact.
    **********************************************************************/

    const double embed = 0.20;

    const double distance = hostRadius + smallRadius * (1.0 - embed);

    if (!RenderSphere(x + centre.x * distance, y + centre.y * distance, z + centre.z * distance, smallRadius))
	return false;

    if (level <= 0)
	return true;

    /**********************************************************************
	Find the three edge midpoints on the spherical surface.
    **********************************************************************/

    const SphereFacePoint19 ab = MidFacePoint19(a, b);
    const SphereFacePoint19 bc = MidFacePoint19(b, c);
    const SphereFacePoint19 ca = MidFacePoint19(c, a);

    /**********************************************************************
	Generate three smaller corner triangles.

	The central triangular region is deliberately omitted,
	producing a Sierpinski-like arrangement.
    **********************************************************************/

    const double nextRadius = smallRadius * 0.5;

    if (!RenderTriangularFace19(x, y, z, hostRadius, a, ab, ca, nextRadius, level - 1, RenderSphere))
	return false;

    if (!RenderTriangularFace19(x, y, z, hostRadius, ab, b, bc, nextRadius, level - 1, RenderSphere))
	return false;

    if (!RenderTriangularFace19(x, y, z, hostRadius, ca, bc, c, nextRadius, level - 1, RenderSphere))
	return false;

    return true;
    }

/**************************************************************************
    Subtype 19 - Triangular gap packing experiment

    A gap is defined by three neighbouring child sphere centres.

    Recursively subdivide the triangle into three smaller
    corner triangles, placing one sphere at each triangle centre.

    Unlike our previous spherical surface patches, these
    positions lie in the plane of the child-centre triangle.

    The caller moves that plane outward from the parent sphere.
**************************************************************************/

struct GapPoint19
    {
    double x, y, z;
    };

static GapPoint19 GapMidpoint19(const GapPoint19& a, const GapPoint19& b)
    {
    return { (a.x + b.x) * 0.5, (a.y + b.y) * 0.5, (a.z + b.z) * 0.5 };
    }

template <typename SphereFn>
static bool RenderGapTriangle19(const GapPoint19& a, const GapPoint19& b, const GapPoint19& c, double sphereRadius, int level, SphereFn& RenderSphere)
    {
    /**********************************************************************
	Render one sphere at the triangle's centre.
    **********************************************************************/

    const double cx = (a.x + b.x + c.x) / 3.0;
    const double cy = (a.y + b.y + c.y) / 3.0;
    const double cz = (a.z + b.z + c.z) / 3.0;

    if (!RenderSphere(cx, cy, cz, sphereRadius))
	return false;

    if (level <= 0)
	return true;

    /**********************************************************************
	Subdivide the triangle.

	Three corner triangles are retained.
	The central triangle is omitted.
    **********************************************************************/

    const GapPoint19 ab = GapMidpoint19(a, b);
    const GapPoint19 bc = GapMidpoint19(b, c);
    const GapPoint19 ca = GapMidpoint19(c, a);

    const double nextRadius = sphereRadius * 0.5;

    if (!RenderGapTriangle19(a, ab, ca, nextRadius, level - 1, RenderSphere))
	return false;

    if (!RenderGapTriangle19(ab, b, bc, nextRadius, level - 1, RenderSphere))
	return false;

    if (!RenderGapTriangle19(ca, bc, c, nextRadius, level - 1, RenderSphere))
	return false;

    return true;
    }
    
/**************************************************************************
    GenerateTwistedTetrahedralSphere19()

    Purpose:
	Generate subtype 19 using recursively replicated spheres
	arranged in locally rotated tetrahedral constructions.

    Method:
	1. Render one sphere at the current centre.
	2. Position four smaller spheres along the current
	   tetrahedral directions.
	3. Rotate each child's tetrahedral directions around
	   its own outward axis using Rodrigues' formula.
	4. Recursively generate all four child constructions.

    Parameters:
	x, y, z        - Centre of the current sphere.
	size           - Size of the current construction.
	stage          - Remaining recursion depth.
	directions     - Four local tetrahedral unit vectors.
	childScale     - Child radius / parent radius.
	tetraSpacing   - Child centre distance / parent radius.
	childRollDeg   - Local rotation in degrees.
	RenderSphere   - Existing ManpWIN sphere-rendering callback.

    Notes:
	No additional satellite spheres are generated.
	The primitive remains one sphere.

	Only subtype 19 uses this experimental construction.
**************************************************************************/

template <typename SphereFn>
static bool GenerateTwistedTetrahedralSphere19(double x, double y, double z, double size, int stage, const double directions[4][3], double childScale, double tetraSpacing, double childRollDeg, 
			SphereFn& RenderSphere, int ColourMode = 1, int Level = 0, int ConstructionColour = 0)
    {
    /**********************************************************************
	Render the current sphere.
    **********************************************************************/

    const double radius = size * sqrt(6.0) / 12.0;

    int Colour = stage;

    switch (ColourMode)
	{
	case 2:
	case 3:
	    Colour = ConstructionColour;
	    break;

	case 4:
	    Colour = Level;
	    break;
	}

    if (!RenderSphere(x, y, z, radius, Colour))
	return false;

    /**********************************************************************
	Terminal recursion level.
    **********************************************************************/

    if (stage <= 0)
	return true;

    /**********************************************************************
	Calculate the size and spacing of the four children.

	childScale controls sphere size.
	tetraSpacing controls centre-to-centre distance.
    **********************************************************************/

    const double childSize = size * childScale;
    const double childDistance = radius * tetraSpacing;

    /**********************************************************************
	Calculate the local rotation angle.

	Rodrigues' formula rotates each direction around the
	current child's outward-pointing axis.
    **********************************************************************/

    const double angle =
	childRollDeg * 3.14159265358979323846 / 180.0;

    const double cosAngle = cos(angle);
    const double sinAngle = sin(angle);

    /**********************************************************************
	Generate four tetrahedral child constructions.
    **********************************************************************/

    for (int i = 0; i < 4; i++)
	{
	/******************************************************************
	    Current child's outward unit direction.
	******************************************************************/

	const double ux = directions[i][0];
	const double uy = directions[i][1];
	const double uz = directions[i][2];

	/******************************************************************
	    Position the child sphere.
	******************************************************************/

	const double childX = x + childDistance * ux;
	const double childY = y + childDistance * uy;
	const double childZ = z + childDistance * uz;

	/******************************************************************
	    Calculate this child's local tetrahedral orientation.

	    Rotate all four directions around the axis U.

	    The direction parallel to U is unchanged, preserving
	    the outward-pointing tip of the child tetrahedron.
	******************************************************************/

	double childDirections[4][3];

	for (int j = 0; j < 4; j++)
	    {
	    const double vx = directions[j][0];
	    const double vy = directions[j][1];
	    const double vz = directions[j][2];

	    const double dot = ux * vx + uy * vy + uz * vz;
	    const double crossX = uy * vz - uz * vy;
	    const double crossY = uz * vx - ux * vz;
	    const double crossZ = ux * vy - uy * vx;

	    childDirections[j][0] = vx * cosAngle + crossX * sinAngle + ux * dot * (1.0 - cosAngle);
	    childDirections[j][1] = vy * cosAngle + crossY * sinAngle + uy * dot * (1.0 - cosAngle);
	    childDirections[j][2] = vz * cosAngle + crossZ * sinAngle + uz * dot * (1.0 - cosAngle);
	    }

	/******************************************************************
	    Generate the complete child construction recursively.

	    The same size, spacing and roll parameters are
	    preserved throughout the recursion.
	******************************************************************/

	int ChildColour = ConstructionColour;

	if (ColourMode == 2 || (ColourMode == 3 && Level == 0))
	    ChildColour = i + 1;

	if (!GenerateTwistedTetrahedralSphere19(childX, childY, childZ, childSize, stage - 1, childDirections, childScale, tetraSpacing, childRollDeg, RenderSphere, ColourMode, Level + 1, ChildColour))
	    return false;
	}

    return true;
    }


/**************************************************************************
    GenerateIteratedTetrahedralSphere()

    Purpose:
	Entry point for subtype 19.

    Method:
	1. Read ChildScale, TetraSpacing and ChildRoll from
	   the ManpWIN fractal parameter array.
	2. Initialise the four standard tetrahedral directions.
	3. Call the recursive generator using those values.

    Parameters:
	x, y, z      - Initial construction centre.
	size         - Initial construction size.
	stage        - Recursion depth.
	RenderSphere - Existing ManpWIN rendering callback.

    Parameter indices:
	param[2] - ChildScale
	param[3] - TetraSpacing
	param[4] - ChildRoll

    Notes:
	The existing subtype 19 dispatcher can continue calling
	this function with its original argument list.

	Subtype 17 remains unchanged.
**************************************************************************/

template <typename SphereFn>
static bool GenerateIteratedTetrahedralSphere(double x, double y, double z, double size, int stage, SphereFn& RenderSphere)
    {
    /**********************************************************************
	Read the experimental subtype 19 parameters once.
    **********************************************************************/

    const double childScale = gManp->param[2];
    const double tetraSpacing = gManp->param[3];
    const double childRollDeg = gManp->param[4];

    /**********************************************************************
	Initialise a regular tetrahedron with unit directions.
    **********************************************************************/

    const double localSqrt3 = sqrt(3.0);

    const double directions[4][3] =
	{
	{ 1.0 / localSqrt3,
	  1.0 / localSqrt3,
	  1.0 / localSqrt3 },

	{ 1.0 / localSqrt3,
	 -1.0 / localSqrt3,
	 -1.0 / localSqrt3 },

	{-1.0 / localSqrt3,
	  1.0 / localSqrt3,
	 -1.0 / localSqrt3 },

	{-1.0 / localSqrt3,
	 -1.0 / localSqrt3,
	  1.0 / localSqrt3 }
	};

    /**********************************************************************
	Generate the recursive tetrahedral sphere construction.
    **********************************************************************/

    const double Mode = gManp->param[5];
    const int ColourMode = (Mode == 2.0 || Mode == 3.0 || Mode == 4.0) ? (int)Mode : 1;

    return GenerateTwistedTetrahedralSphere19(x, y, z, size, stage, directions, childScale, tetraSpacing, childRollDeg, RenderSphere, ColourMode);
    }

/**************************************************************************
    GetMengerBranchColour()

    Preserve the original accumulated colour in mode 1.
    Mode 2 uses the final child direction, mode 3 the first,
    and mode 4 the second (or first when there is only one level).
**************************************************************************/

static int GetMengerBranchColour(int ColourMode, int Level, int ConstructionColour, int Branch, int LegacyIncrement)
    {
    switch (ColourMode)
	{
	case 2:
	    return Branch;

	case 3:
	    return (Level == 0) ? Branch : ConstructionColour;

	case 4:
	    return (Level <= 1) ? Branch : ConstructionColour;

	default:
	    return ConstructionColour + LegacyIncrement;
	}
    }

/**************************************************************************
    Generate and render a recursive cube-based fractal.

    Subtypes:
	0 = Classic Menger sponge   (20 children)
	1 = Vicsek 3D cross	    (7 children)
	2 = Vicsek 3D Corner Cross  (9 children)
	3 = 3D Cantor Dust	    (8 children)

    Render each terminal cube immediately using the Z-buffer.

    Propagate cancellation through all recursion levels.
**************************************************************************/

template <typename RenderFn>
static bool GenerateMengerLevel(double x, double y, double z, double size, int depth, int subtype, RenderFn& RenderCube, int parentDirection = -1, int ConstructionColour = 0, int ColourMode = 1, int Level = 0)
    {
    /**********************************************************************
	Subtype 9: Crossed Menger - Triangular Prism.

	Experimental 15-child construction.

	Divide the triangular cross-section into thirds.
	Six upright triangles fit within the parent triangle.

	Divide the prism length into three layers:
	    Back layer:   6 triangular prisms
	    Middle layer: 3 corner prisms
	    Front layer:  6 triangular prisms

	Total: 15 children, each scaled by 1/3.

	This arrangement is experimental, pending verification
	against Paul Bourke's original POV-Ray construction.
    **********************************************************************/

    if (subtype == 9)
	{
	if (depth <= 0)
	    {
	    MengerCube prism = { x, y, z, size, ConstructionColour };
	    return RenderCube(prism);
	    }

	const double childSize = size / 3.0;

	// Triangle vertices, matching DrawMengerTriangularPrism().
	const double h = sqrt(3.0) / 6.0;

	static const double triangle[3][2] =
	    {
	    {-0.5, -0.28867513459481287},
	    { 0.5, -0.28867513459481287},
	    { 0.0,  0.57735026918962573}
	    };

	// Three layers along the prism's Z axis.
	for (int layer = -1; layer <= 1; layer++)
	    {
	    const double childZ = z + layer * childSize;

	    // Six upright triangular cells of side length 1/3.
	    for (int j = 0; j < 3; j++)
		for (int i = 0; i < 3 - j; i++)
		    {
		    // In the middle layer retain only the
		    // three corner triangular prisms.
		    if (layer == 0 &&
			!((i == 0 && j == 0) ||
			(i == 2 && j == 0) ||
			    (i == 0 && j == 2)))
			continue;

		    // Centroid of the smaller triangle.
		    const double u = (3.0 * i + 1.0) / 9.0;
		    const double v = (3.0 * j + 1.0) / 9.0;

		    const double localX = triangle[0][0] + u * (triangle[1][0] - triangle[0][0]) + v * (triangle[2][0] - triangle[0][0]);
		    const double localY = triangle[0][1] + u * (triangle[1][1] - triangle[0][1]) + v * (triangle[2][1] - triangle[0][1]);

		    const int Branch = (layer + 1) * 6 + j * 3 - j * (j - 1) / 2 + i;

		    if (!GenerateMengerLevel(x + localX * size, y + localY * size, childZ, childSize, depth - 1, subtype, RenderCube, -1, GetMengerBranchColour(ColourMode, Level, ConstructionColour, Branch, Branch), ColourMode, Level + 1))
			return false;
		    }
	    }

	return true;
	}

    // Additive cubic crystal growth
    if (subtype == 13)
	{
	int Colour = depth;

	switch (ColourMode)
	    {
	    case 2:
	    case 3:
		Colour = ConstructionColour;
		break;

	    case 4:
		Colour = Level;
		break;
	    }

	MengerCube cube = { x, y, z, size, Colour };

	if (!RenderCube(cube))
	    return false;

	if (depth <= 0)
	    return true;

	static const int directions[6][3] =
	    {
	    {-1,0,0}, {1,0,0},
	    {0,-1,0}, {0,1,0},
	    {0,0,-1}, {0,0,1}
	    };

	const double childSize = size * 0.5;
	const double offset = (size + childSize) / 2.0;

	for (int i = 0; i < 6; i++)
	    {
	    if (parentDirection >= 0 && i == (parentDirection ^ 1))
		continue;

	    const int ChildColour = GetMengerBranchColour(ColourMode, Level, ConstructionColour, i + 1, 0);

	    if (!GenerateMengerLevel(x + directions[i][0] * offset, y + directions[i][1] * offset, z + directions[i][2] * offset, childSize, depth - 1, subtype, RenderCube, i, ChildColour, ColourMode, Level + 1))
		return false;
	    }

	return true;
	}

    /**********************************************************************
	Subtype 15: Spherical Tetrahedron.

	Render a sphere in the central octahedral cavity.
	Recursively generate four half-sized tetrahedral regions.
	Retain the spheres at every level.
    **********************************************************************/

    if (subtype == 15)
	{
	int Colour = depth;

	switch (ColourMode)
	    {
	    case 2:
	    case 3:
		Colour = ConstructionColour;
		break;

	    case 4:
		Colour = Level;
		break;
	    }

	// Calculate the centroid of the tetrahedron.
	double cx = 0.0, cy = 0.0, cz = 0.0;

	for (int i = 0; i < 4; i++)
	    {
	    cx += tetraVertices[i][0];
	    cy += tetraVertices[i][1];
	    cz += tetraVertices[i][2];
	    }

	const MengerCube sphere =
	    {
	    x + cx * size * 0.25,
	    y + cy * size * 0.25,
	    z + cz * size * 0.25,
	    size,
	    Colour
	    };

	if (!RenderCube(sphere))
	    return false;

	if (depth <= 0)
	    return true;

	const double childSize = size * 0.5;

	for (int i = 0; i < 4; i++)
	    {
	    const int ChildColour = GetMengerBranchColour(ColourMode, Level, ConstructionColour, i + 1, 0);

	    if (!GenerateMengerLevel(x + tetraVertices[i][0] * childSize, y + tetraVertices[i][1] * childSize, z + tetraVertices[i][2] * childSize, childSize, depth - 1, subtype, RenderCube, -1, ChildColour, ColourMode, Level + 1))
		return false;
	    }

	return true;
	}

    if (depth <= 0)
	{
	MengerCube cube = { x, y, z, size, ConstructionColour };
	return RenderCube(cube);
	}

    /**********************************************************************
	Subtype 4: Square-based Sierpinski pyramid.

	Generate five half-sized pyramids:
	    Four at the corners of the base.
	    One at the apex.

	Propagate cancellation through the recursive calls.
    **********************************************************************/

    if (subtype == 4)
	{
	const double childSize = size / 2.0;
	const double offset = size / 4.0;

	// Four pyramids at the base.
	for (int iz = -1; iz <= 1; iz += 2)
	    for (int ix = -1; ix <= 1; ix += 2)
		{
		const int Branch = (ix + 1) / 2 + iz + 1;

		if (!GenerateMengerLevel(x + ix * offset, y - offset, z + iz * offset, childSize, depth - 1, subtype, RenderCube, -1, GetMengerBranchColour(ColourMode, Level, ConstructionColour, Branch, Branch), ColourMode, Level + 1))
		    return false;
		}

	// One pyramid at the apex.
	return GenerateMengerLevel(x, y + offset, z, childSize, depth - 1, subtype, RenderCube, -1, GetMengerBranchColour(ColourMode, Level, ConstructionColour, 4, 4), ColourMode, Level + 1);
	}

    /**********************************************************************
	Subtype 5: Sierpinski tetrahedron.

	Generate four half-sized tetrahedra, one at each vertex
	of the parent tetrahedron.

	Use the same vertex table as the drawing routine.
    **********************************************************************/

    if (subtype == 5)
	{
	const double childSize = size / 2.0;

	for (int i = 0; i < 4; i++)
	    {
	    if (!GenerateMengerLevel(x + tetraVertices[i][0] * childSize, y + tetraVertices[i][1] * childSize, z + tetraVertices[i][2] * childSize, childSize, depth - 1, subtype, RenderCube, -1, GetMengerBranchColour(ColourMode, Level, ConstructionColour, i, i), ColourMode, Level + 1))
		return false;
	    }

	return true;
	}

    // Jerusalem Cube - 8 corner cubes and 12 smaller edge cubes
    if (subtype == 11)
	{
	const double k = sqrt(2.0) - 1.0;
	const double largeSize = size * k;
	const double smallSize = size * k * k;
	const double largeOffset = (size - largeSize) / 2.0;
	const double smallOffset = (size - smallSize) / 2.0;

	for (int iz = -1; iz <= 1; iz++)
	    for (int iy = -1; iy <= 1; iy++)
		for (int ix = -1; ix <= 1; ix++)
		    {
		    const int centres = (ix == 0) + (iy == 0) + (iz == 0);
		    if (centres > 1)
			continue;

		    const double childSize = centres == 0 ? largeSize : smallSize;
		    const double offset = centres == 0 ? largeOffset : smallOffset;

		    const int Branch = (ix + 1) + 3 * (iy + 1) + 9 * (iz + 1);
		    const int Colour = GetMengerBranchColour(ColourMode, Level, ConstructionColour, Branch, centres == 0 ? 0 : 1);

		    if (!GenerateMengerLevel(x + ix * offset, y + iy * offset, z + iz * offset, childSize, depth - 1, subtype, RenderCube, -1, Colour, ColourMode, Level + 1))
			return false;
		    }
	return true;
	}

    // Recursive polyhedral fractals
    const MengerPolyhedron *poly = GetMengerPolyhedron(subtype);

    if (poly)
	{
	const double childSize = size * poly->scale;
	const double offset = size - childSize;

	for (int i = 0; i < poly->vertexCount; i++)
	    {
	    if (!GenerateMengerLevel(x + poly->vertices[i][0] * offset, y + poly->vertices[i][1] * offset, z + poly->vertices[i][2] * offset, childSize, depth - 1, subtype, RenderCube, -1, GetMengerBranchColour(ColourMode, Level, ConstructionColour, i, i), ColourMode, Level + 1))
		return false;
	    }
	return true;
	}

    const double childSize = size / 3.0;

    for (int iz = -1; iz <= 1; iz++)
	for (int iy = -1; iy <= 1; iy++)
	    for (int ix = -1; ix <= 1; ix++)
		{
		int centres = (ix == 0) + (iy == 0) + (iz == 0);

		switch (subtype)
		    {
		    case 1:     // Vicsek 3D cross
			if (centres < 2)
			    continue;
			break;

		    case 2:     // Vicsek 3D Corner Cross - 9 cubes
			if (centres != 0 && centres != 3)
			    continue;
			break;

		    case 3:     // 3D Cantor Dust - 8 cubes
			if (centres != 0)
			    continue;
			break;

		    case 10:     // Mosely Snowflake - 19 cubes
			if (centres == 0)
			    continue;
			break;

		    case 12:    // 3D Edge Sponge - 12 cubes
			if (centres != 1)
			    continue;
			break;

		    default:    // Classic Menger sponge
			if (centres >= 2)
			    continue;
			break;
		    }

		const int Branch = (ix + 1) + 3 * (iy + 1) + 9 * (iz + 1);
		const int Colour = GetMengerBranchColour(ColourMode, Level, ConstructionColour, Branch, Branch);

		if (!GenerateMengerLevel(x + ix * childSize, y + iy * childSize, z + iz * childSize, childSize, depth - 1, subtype, RenderCube, -1, Colour, ColourMode, Level + 1))
		    return false;
		}

    return true;
    }

/**************************************************************************
    MengerLighting

    Direction and intensity of the main and fill lights.
    Light directions are defined in camera coordinates.
**************************************************************************/

struct MengerLighting
    {
    double mainX, mainY, mainZ;
    double fillX, fillY, fillZ;
    double ambient, diffuse, fill;
    };

/**************************************************************************
    Cached Menger lighting.

    Initialised once at the start of RunMengerSponge().
    Shared by the polygon and sphere rendering functions.

    Assumes only one Menger render is active at a time.
**************************************************************************/

static MengerLighting CurrentMengerLighting;

/**************************************************************************
    GetMengerLighting()

    Convert the lighting parameters into unit direction vectors.

    Construct lighting directions and intensities from six parameters.

    Both normal rendering and interactive preview use this routine.


    Azimuth:
          0 degrees = +X
         90 degrees = +Y

    Elevation:
          0 degrees = XY plane
         90 degrees = towards the viewer (+Z)

    The fill light shares the main light's elevation.
**************************************************************************/

static MengerLighting GetMengerLighting(const double Lighting[6])
    {
    const double radians = 3.14159265358979323846 / 180.0;
    const double azimuth = Lighting[0] * radians;
    const double elevation = Lighting[1] * radians;
    const double fillAzimuth = Lighting[4] * radians;
    const double horizontal = cos(elevation);

    MengerLighting light;

    light.mainX = horizontal * cos(azimuth);
    light.mainY = horizontal * sin(azimuth);
    light.mainZ = sin(elevation);

    light.fillX = horizontal * cos(fillAzimuth);
    light.fillY = horizontal * sin(fillAzimuth);
    light.fillZ = sin(elevation);

    light.ambient = Lighting[2] / 100.0;
    light.diffuse = Lighting[3] / 100.0;
    light.fill = Lighting[5] / 100.0;

    return light;
    }

/**************************************************************************
    GetMengerBrightness()

    Calculate ambient, main diffuse and fill illumination
    for a normalised surface normal.

    Negative diffuse contributions are discarded.
    Final brightness is clamped to [0,1].
**************************************************************************/

static double GetMengerBrightness(const MengerLighting& light, double nx, double ny, double nz)
    {
    double mainDiffuse = nx * light.mainX + ny * light.mainY + nz * light.mainZ;
    double fillDiffuse = nx * light.fillX + ny * light.fillY + nz * light.fillZ;

    if (mainDiffuse < 0.0) mainDiffuse = 0.0;
    if (fillDiffuse < 0.0) fillDiffuse = 0.0;

    double brightness = light.ambient + light.diffuse * mainDiffuse + light.fill * fillDiffuse;

    if (brightness < 0.0) brightness = 0.0;
    if (brightness > 1.0) brightness = 1.0;

    return brightness;
    }

enum MengerPreviewType
    {
    MENGER_PREVIEW_CUBE,
    MENGER_PREVIEW_SPHERE
    };

struct MengerPreviewPrimitive
    {
    MengerPreviewType Type;
    double x, y, z;
    double size;
    int ConstructionStage = -1;
    int ObjectType = 1;			// 1=Cube, 3-8=Polyhedral primitives
    int RotationAxis = -1;
    double RotationAngle = 0.0;
    double RodWidth = 0.0;
    double RodDX = 0.0;
    double RodDY = 0.0;
    double RodDZ = 0.0;
    };

static std::vector<MengerPreviewPrimitive> MengerPreviewGeometry;

/**************************************************************************
    Menger perspective projection.

    View3D.Perspective: 0 = orthographic, 1..100 = perspective strength.
    The camera is on the positive Z axis.  Larger Z is nearer.

    The original orthographic code remains unchanged when disabled.
    Perspective uses one pinhole camera and the same geometric depth
    convention in both preview and full-resolution rendering.
**************************************************************************/

static const double MENGER_PERSPECTIVE_MAX = 100.0;
static const double MENGER_PERSPECTIVE_FACTOR = 0.4;		// adjust this one to change the aggression of perspective view

static double MengerCameraDistance(double viewSpan, double perspective)
    {
    if (perspective <= 0.0 || viewSpan <= 0.0)
        return 0.0;

    const double strength = (std::min)(perspective, MENGER_PERSPECTIVE_MAX);
    return MENGER_PERSPECTIVE_FACTOR * viewSpan * MENGER_PERSPECTIVE_MAX / strength;
    }

static bool MengerPerspectiveProject(double x, double y, double z,
    double eyeX, double eyeY, double eyeZ,
    double screenX, double screenY, double xscale, double yscale,
    double& sx, double& sy)
    {
    const double denominator = eyeZ - z;

    if (denominator <= eyeZ * 1.0e-6)
        return false;  // At or behind the near camera plane.

    const double factor = eyeZ / denominator;
    sx = screenX + (x - eyeX) * xscale * factor;
    sy = screenY - (y - eyeY) * yscale * factor;
    return true;
    }

/**************************************************************************
    MengerPerspectivePlaneDepth()

    Intersect a pixel's camera ray with the plane of a polygon face.
    Unlike orthographic rendering, perspective Z is not linear in
    screen X and Y.  Return false for a parallel/invalid intersection.
**************************************************************************/

static bool MengerPerspectivePlaneDepth(double nx, double ny, double nz,
    double x0, double y0, double z0,
    double eyeX, double eyeY, double eyeZ,
    double ux, double uy, double& pixelZ)
    {
    const double denominator = nz - (nx * ux + ny * uy) / eyeZ;

    if (fabs(denominator) < 1.0e-12)
        return false;

    pixelZ = (nx * (x0 - eyeX - ux) + ny * (y0 - eyeY - uy) + nz * z0) / denominator;
    return std::isfinite(pixelZ) && pixelZ < eyeZ;
    }

/**************************************************************************
    MengerPerspectiveSphereSurface()

    Intersect a camera ray with a sphere.  Return the nearest visible
    surface point, its depth and outward unit normal for lighting.
**************************************************************************/

static bool MengerPerspectiveSphereSurface(double cx, double cy, double cz, double r,
    double eyeX, double eyeY, double eyeZ, double ux, double uy,
    double& z, double& nx, double& ny, double& nz)
    {
    const double ox = eyeX - cx;
    const double oy = eyeY - cy;
    const double oz = eyeZ - cz;
    const double a = ux * ux + uy * uy + eyeZ * eyeZ;
    const double b = ox * ux + oy * uy - oz * eyeZ;

    // The cross-product form avoids cancellation of large camera
    // distances when drawing tiny spheres in deep constructions.
    const double crossX = -oy * eyeZ - oz * uy;
    const double crossY = oz * ux + ox * eyeZ;
    const double crossZ = ox * uy - oy * ux;
    const double surface = r * r - (crossX * crossX + crossY * crossY + crossZ * crossZ) / a;

    if (surface < 0.0)
        return false;

    const double closest = -b / a;
    const double offset = sqrt(surface / a);
    double t = closest - offset;

    if (t < 0.0)
        t = closest + offset;

    if (t < 0.0)
        return false;

    const double px = eyeX + ux * t;
    const double py = eyeY + uy * t;
    z = eyeZ * (1.0 - t);
    nx = (px - cx) / r;
    ny = (py - cy) / r;
    nz = (z - cz) / r;
    return z < eyeZ;
    }

// The full-resolution rendering path has one active Menger camera.
static double CurrentMengerCameraDistance = 0.0;
static double CurrentMengerCameraX = 0.0;
static double CurrentMengerCameraY = 0.0;

/**************************************************************************
    UseMengerConstructionColours()

    Construction colouring is controlled by the final active
    parameter in every Menger database entry.
**************************************************************************/

static bool UseMengerConstructionColours()
    {
    const int index = MengerSpecific[gManp->subtype].numparams - 1;

    return index >= 0 && index < NUMPARAM && gManp->param[index] != 0.0;
    }

/**************************************************************************
    GetMengerConstructionColour()

    Shared construction colours for recursive 3D geometry.

    Used by both the main renderer and interactive preview.

    Negative indices retain normal palette colouring.
    Positive indices cycle through the construction colour table.
**************************************************************************/

static bool GetMengerConstructionColour(int ConstructionStage, RGBTRIPLE& colour)
    {
    static const BYTE ConstructionColours[][3] =
	{
	{ 40,  80, 255},     // Blue
	{ 40, 255,  40},     // Green
	{255,  40,  40},     // Red
	{255, 255,   0},     // Yellow
	{255,  40, 255},     // Magenta
	{ 40, 255, 255},     // Cyan
	{255, 128,   0},     // Orange
	{144,  40, 255},     // Violet
	{160, 255,  40},     // Lime
	{255, 128, 176},     // Pink
	{  0, 176, 144},     // Turquoise
	{255, 255, 255}      // White
	};

    const int ColourCount = sizeof(ConstructionColours) / sizeof(ConstructionColours[0]);

    if (ConstructionStage < 0)
	return false;

    const int Index = ConstructionStage % ColourCount;

    colour.rgbtRed = ConstructionColours[Index][0];
    colour.rgbtGreen = ConstructionColours[Index][1];
    colour.rgbtBlue = ConstructionColours[Index][2];

    return true;
    }

/**************************************************************************
    DrawMengerPreviewCubes()

    Draw rotated, illuminated cubes, tetrahedra and spheres into CPreview.
    All primitives share one preview DIB and one independent Z-buffer.

    The name is historical: cube-style primitives now include both cubes
    and tetrahedra.  Spheres continue to use the sphere list.
**************************************************************************/

static void DrawMengerPreviewCubes(CPreview& Preview, const double Rotation[3], const double Lighting[6], double Perspective, const MengerCube *Cubes, size_t CubeCount, const MengerPreviewPrimitive *Spheres, size_t SphereCount)
    {
    if (!Preview.OpenDlgFlag || (CubeCount == 0 && SphereCount == 0) ||
	(CubeCount && !Cubes) || (SphereCount && !Spheres) ||
	Preview.PreviewDib.BitsPerPixel != 24 || Preview.PreviewDib.DibPixels.empty())
	return;

    const int width = Preview.PreviewWidth;
    const int height = Preview.PreviewHeight;

    if (width <= 0 || height <= 0)
	return;

    CDib& Dib = Preview.PreviewDib;

    Dib.ClearDib(0, 0, 0);

    /**********************************************************************
	Build an independent preview Z-buffer.
    **********************************************************************/

    std::vector<float> ZBuffer((size_t)width * (size_t)height,
	-(std::numeric_limits<float>::infinity)());

    /**********************************************************************
	Initialise rotation using ManpWIN's existing matrix convention.
    **********************************************************************/

    CMatrix Mat;
    Mat.InitTransformation(0.0, 0.0, 0.0, Rotation[0], Rotation[1], Rotation[2]);

    /**********************************************************************
	Calculate lighting from the preview values.

	These may differ from gManp->View3D until OK is pressed.
    **********************************************************************/

    const MengerLighting Light = GetMengerLighting(Lighting);

    /**********************************************************************
	Automatically centre and scale the cached geometry.

	Use a bounding sphere so the construction remains visible
	at every rotation angle.
    **********************************************************************/

    double minX = DBL_MAX, minY = DBL_MAX, minZ = DBL_MAX;
    double maxX = -DBL_MAX, maxY = -DBL_MAX, maxZ = -DBL_MAX;

    /**********************************************************************
	Calculate the actual bounds of each polygonal primitive.

	Reuse the shared geometric vertex definitions.
	Cubes use their normal half-size bounds.
    **********************************************************************/

    for (size_t i = 0; i < CubeCount; i++)
	{
	const MengerCube& cube = Cubes[i];

	const double(*vertices)[3] = nullptr;
	int vertexCount = 0;

	const MengerPolyhedron *poly = GetMengerObjectPolyhedron(cube.ObjectType);

	if (poly)
	    {
	    vertices = poly->vertices;
	    vertexCount = poly->vertexCount;
	    }
	else
	    {
	    switch (cube.ObjectType)
		{
		case 3:
		    vertices = tetraVertices;
		    vertexCount = 4;
		    break;

		case 7:
		    vertices = pyramidVertices;
		    vertexCount = 5;
		    break;

		case 8:
		    vertices = prismVertices;
		    vertexCount = 6;
		    break;
		}
	    }

	if (vertices)
	    {
	    // Calculate bounds using the actual primitive vertices.

	    for (int v = 0; v < vertexCount; v++)
		{
		const double x = cube.x + vertices[v][0] * cube.size;
		const double y = cube.y + vertices[v][1] * cube.size;
		const double z = cube.z + vertices[v][2] * cube.size;

		if (x < minX) minX = x;
		if (y < minY) minY = y;
		if (z < minZ) minZ = z;

		if (x > maxX) maxX = x;
		if (y > maxY) maxY = y;
		if (z > maxZ) maxZ = z;
		}
	    }
	else
	    {
	    // Standard cube bounds.

	    const double halfSize = cube.size * 0.5;

	    if (cube.x - halfSize < minX) minX = cube.x - halfSize;
	    if (cube.y - halfSize < minY) minY = cube.y - halfSize;
	    if (cube.z - halfSize < minZ) minZ = cube.z - halfSize;

	    if (cube.x + halfSize > maxX) maxX = cube.x + halfSize;
	    if (cube.y + halfSize > maxY) maxY = cube.y + halfSize;
	    if (cube.z + halfSize > maxZ) maxZ = cube.z + halfSize;
	    }
	}

    /**********************************************************************
	Include cached spheres in the same unrotated geometry bounds.
	This keeps mixed constructions correctly centred.
    **********************************************************************/

    for (size_t i = 0; i < SphereCount; i++)
	{
	const MengerPreviewPrimitive& sphere = Spheres[i];
	const double r = sphere.size;

	if (sphere.x - r < minX) minX = sphere.x - r;
	if (sphere.y - r < minY) minY = sphere.y - r;
	if (sphere.z - r < minZ) minZ = sphere.z - r;
	if (sphere.x + r > maxX) maxX = sphere.x + r;
	if (sphere.y + r > maxY) maxY = sphere.y + r;
	if (sphere.z + r > maxZ) maxZ = sphere.z + r;
	}

    if (minX > maxX || minY > maxY || minZ > maxZ)
	return;

    const double centreX = (minX + maxX) * 0.5;
    const double centreY = (minY + maxY) * 0.5;
    const double centreZ = (minZ + maxZ) * 0.5;

    const double dx = (maxX - minX) * 0.5;
    const double dy = (maxY - minY) * 0.5;
    const double dz = (maxZ - minZ) * 0.5;

    const double radius = sqrt(dx * dx + dy * dy + dz * dz);
    const double scale =
	(radius > 1.0e-12) ?
	PREVIEWSCALE * (double)((width < height) ? width : height) / radius :
	1.0;

    const double cameraDistance = MengerCameraDistance(2.0 * radius, Perspective);

    /**********************************************************************
	Common polygon face rasteriser.

	Supports both quadrilateral cube faces and triangular tetrahedron
	faces using the same preview Z-buffer.
    **********************************************************************/

    auto RasteriseFace =
	[&](const int *f, int verticesInFace,
	    const double *rx, const double *ry, const double *rz,
	    const double *sx, const double *sy,
	    int paletteIndex, int ConstructionStage)
	{
	const double ax = rx[f[1]] - rx[f[0]];
	const double ay = ry[f[1]] - ry[f[0]];
	const double az = rz[f[1]] - rz[f[0]];

	const double bx = rx[f[2]] - rx[f[0]];
	const double by = ry[f[2]] - ry[f[0]];
	const double bz = rz[f[2]] - rz[f[0]];

	double nx = ay * bz - az * by;
	double ny = az * bx - ax * bz;
	double nz = ax * by - ay * bx;

	const double length = sqrt(nx * nx + ny * ny + nz * nz);

	if (length <= 1.0e-12)
	    return;

	nx /= length;
	ny /= length;
	nz /= length;

	/******************************************************************
	    Back-face culling.
	******************************************************************/

	if (cameraDistance > 0.0)
	    {
	    const double facing =
		nx * (-rx[f[0]]) +
		ny * (-ry[f[0]]) +
		nz * (cameraDistance - rz[f[0]]);

	    if (facing <= 1.0e-12)
		return;

	    for (int j = 0; j < verticesInFace; j++)
		{
		if (rz[f[j]] >= cameraDistance * (1.0 - 1.0e-6))
		    return;     // Near-plane clipping deferred.
		}
	    }
	else if (nz <= 1.0e-12)
	    {
	    return;
	    }

	const double brightness = GetMengerBrightness(Light, nx, ny, nz);

	RGBTRIPLE faceColour;

	if (!UseMengerConstructionColours() ||
	    !GetMengerConstructionColour(ConstructionStage, faceColour))
	    {
	    if (gManp->subtype == 25 || gManp->subtype == 26)
		paletteIndex = (int)gManp->param[1];

	    gManp->OthFn.GetMengerPreviewRGB(paletteIndex, &faceColour);
	    }

	const BYTE red = (BYTE)(faceColour.rgbtRed * brightness);
	const BYTE green = (BYTE)(faceColour.rgbtGreen * brightness);
	const BYTE blue = (BYTE)(faceColour.rgbtBlue * brightness);

	/******************************************************************
	    Calculate the projected face bounds.
	******************************************************************/

	double faceMinX = sx[f[0]], faceMaxX = sx[f[0]];
	double faceMinY = sy[f[0]], faceMaxY = sy[f[0]];

	for (int j = 1; j < verticesInFace; j++)
	    {
	    const int k = f[j];

	    if (sx[k] < faceMinX) faceMinX = sx[k];
	    if (sx[k] > faceMaxX) faceMaxX = sx[k];
	    if (sy[k] < faceMinY) faceMinY = sy[k];
	    if (sy[k] > faceMaxY) faceMaxY = sy[k];
	    }

	if (faceMaxX < 0.0 || faceMaxY < 0.0 ||
	    faceMinX >= width || faceMinY >= height)
	    return;

	const int left = (int)((faceMinX < 0.0) ? 0.0 : floor(faceMinX));
	const int right = (int)((faceMaxX >= width) ? width - 1 : ceil(faceMaxX));
	const int top = (int)((faceMinY < 0.0) ? 0.0 : floor(faceMinY));
	const int bottom = (int)((faceMaxY >= height) ? height - 1 : ceil(faceMaxY));

	const double dzdx = (cameraDistance > 0.0) ? 0.0 : -nx / (nz * scale);
	const double dzdy = (cameraDistance > 0.0) ? 0.0 : ny / (nz * scale);

	for (int y = top; y <= bottom; y++)
	    {
	    const size_t row = (size_t)(height - 1 - y) * (size_t)Dib.WidthBytes;

	    for (int x = left; x <= right; x++)
		{
		bool positive = false;
		bool negative = false;

		/**********************************************************
		    Point-in-polygon test on the projected face.
		**********************************************************/

		for (int j = 0; j < verticesInFace; j++)
		    {
		    const int a = f[j];
		    const int b = f[(j + 1) % verticesInFace];

		    const double cross =
			(sx[b] - sx[a]) * (y + 0.5 - sy[a]) -
			(sy[b] - sy[a]) * (x + 0.5 - sx[a]);

		    if (cross > 0.0) positive = true;
		    if (cross < 0.0) negative = true;
		    }

		if (positive && negative)
		    continue;

		/**********************************************************
		    Calculate pixel depth and test visibility.
		**********************************************************/

		double pixelZ;

		if (cameraDistance > 0.0)
		    {
		    const double ux = ((double)x + 0.5 - width * 0.5) / scale;
		    const double uy = (height * 0.5 - ((double)y + 0.5)) / scale;

		    if (!MengerPerspectivePlaneDepth(
			nx, ny, nz,
			rx[f[0]], ry[f[0]], rz[f[0]],
			0.0, 0.0, cameraDistance,
			ux, uy, pixelZ))
			continue;
		    }
		else
		    {
		    pixelZ = rz[f[0]] +
			dzdx * (x + 0.5 - sx[f[0]]) +
			dzdy * (y + 0.5 - sy[f[0]]);
		    }

		const size_t index = (size_t)y * (size_t)width + (size_t)x;

		if ((float)pixelZ <= ZBuffer[index])
		    continue;

		ZBuffer[index] = (float)pixelZ;

		BYTE *pixel = Dib.DibPixels.data() + row + (size_t)x * 3;
		pixel[0] = blue;
		pixel[1] = green;
		pixel[2] = red;
		}
	    }
	};

    /**********************************************************************
	Render cube-style primitives.

	ObjectType controls whether a record is drawn as a cube or
	as a regular tetrahedron.
    **********************************************************************/

    for (size_t cubeIndex = 0; cubeIndex < CubeCount; cubeIndex++)
	{
	const MengerCube& cube = Cubes[cubeIndex];

	const MengerPolyhedron *poly = GetMengerObjectPolyhedron(cube.ObjectType);

	if (poly)
	    {
	    /**************************************************************
		Regular polyhedron preview.
		Reuse the geometry shared with the main renderer.
	    **************************************************************/

	    double rx[20], ry[20], rz[20];
	    double sx[20], sy[20];

	    for (int i = 0; i < poly->vertexCount; i++)
		{
		double x = cube.x + poly->vertices[i][0] * cube.size;
		double y = cube.y + poly->vertices[i][1] * cube.size;
		double z = cube.z + poly->vertices[i][2] * cube.size;

		RotateMengerPrimitiveVertex(x, y, z, cube.x, cube.y, cube.z, cube.RotationAxis, cube.RotationAngle);
		Mat.DoTransformation(&rx[i], &ry[i], &rz[i], x - centreX, y - centreY, z - centreZ);

		if (cameraDistance > 0.0)
		    {
		    if (!MengerPerspectiveProject(rx[i], ry[i], rz[i], 0.0, 0.0, cameraDistance, width * 0.5, height * 0.5, scale, scale, sx[i], sy[i]))
			{
			sx[i] = -1.0e20;
			sy[i] = -1.0e20;
			}
		    }
		else
		    {
		    sx[i] = width * 0.5 + rx[i] * scale;
		    sy[i] = height * 0.5 - ry[i] * scale;
		    }
		}

	    for (int face = 0; face < poly->faceCount; face++)
		{
		const int colour = (gManp->subtype == 24 || gManp->subtype == 25) ?
		    (int)gManp->param[1] :
		    (int)gManp->param[1 + face % poly->colourCount];

		RasteriseFace(poly->faces[face], poly->verticesPerFace, rx, ry, rz, sx, sy, colour, cube.ConstructionStage);
		}
	    }
	else if (cube.ObjectType == 7 || cube.ObjectType == 8)
	    {
	    /**************************************************************
		Square-based pyramid and triangular prism previews.

		Both contain triangular and quadrilateral faces.
		Share the vertex projection and polygon rasterisation.
	    **************************************************************/

	    const bool IsPyramid = (cube.ObjectType == 7);

	    const double(*vertices)[3] = IsPyramid ? pyramidVertices : prismVertices;
	    const int(*faces)[4] = IsPyramid ? pyramidFaces : prismFaces;
	    const int *faceSizes = IsPyramid ? pyramidFaceSizes : prismFaceSizes;

	    const int vertexCount = IsPyramid ? 5 : 6;

	    double rx[6], ry[6], rz[6];
	    double sx[6], sy[6];

	    for (int i = 0; i < vertexCount; i++)
		{
		double x = cube.x + vertices[i][0] * cube.size;
		double y = cube.y + vertices[i][1] * cube.size;
		double z = cube.z + vertices[i][2] * cube.size;

		RotateMengerPrimitiveVertex(x, y, z, cube.x, cube.y, cube.z, cube.RotationAxis, cube.RotationAngle);
		Mat.DoTransformation(&rx[i], &ry[i], &rz[i], x - centreX, y - centreY, z - centreZ);

		if (cameraDistance > 0.0)
		    {
		    if (!MengerPerspectiveProject(rx[i], ry[i], rz[i], 0.0, 0.0, cameraDistance, width * 0.5, height * 0.5, scale, scale, sx[i], sy[i]))
			{
			sx[i] = -1.0e20;
			sy[i] = -1.0e20;
			}
		    }
		else
		    {
		    sx[i] = width * 0.5 + rx[i] * scale;
		    sy[i] = height * 0.5 - ry[i] * scale;
		    }
		}

	    for (int face = 0; face < 5; face++)
		{
		const int colourIndex = (gManp->subtype == 24 || gManp->subtype == 25) ?
		    1 : (IsPyramid ? 1 + face : prismColourIndices[face]);

		const int colour = (int)gManp->param[colourIndex];

		RasteriseFace(faces[face], faceSizes[face], rx, ry, rz, sx, sy, colour, cube.ConstructionStage);
		}
	    }
	else if (cube.ObjectType == 3)
	    {
	    /**************************************************************
		Tetrahedron preview
	    **************************************************************/

	    double rx[4], ry[4], rz[4];
	    double sx[4], sy[4];

	    for (int i = 0; i < 4; i++)
		{
		double x = cube.x + tetraVertices[i][0] * cube.size;
		double y = cube.y + tetraVertices[i][1] * cube.size;
		double z = cube.z + tetraVertices[i][2] * cube.size;

		RotateMengerPrimitiveVertex(x, y, z, cube.x, cube.y, cube.z, cube.RotationAxis, cube.RotationAngle);
		Mat.DoTransformation(&rx[i], &ry[i], &rz[i], x - centreX, y - centreY, z - centreZ);

		if (cameraDistance > 0.0)
		    {
		    if (!MengerPerspectiveProject(
			rx[i], ry[i], rz[i],
			0.0, 0.0, cameraDistance,
			width * 0.5, height * 0.5,
			scale, scale, sx[i], sy[i]))
			{
			sx[i] = -1.0e20;
			sy[i] = -1.0e20;
			}
		    }
		else
		    {
		    sx[i] = width * 0.5 + rx[i] * scale;
		    sy[i] = height * 0.5 - ry[i] * scale;
		    }
		}

	    const int tetraFaceColours[4] =
		{
		(int)gManp->param[1],
		(int)gManp->param[2],
		(int)gManp->param[3],
		(int)gManp->param[4]
		};

	    for (int face = 0; face < 4; face++)
		{
		const int colour =
		    (gManp->subtype == 24 || gManp->subtype == 25) ?
		    (int)gManp->param[1] :
		    tetraFaceColours[face];

		RasteriseFace(
		    tetraFaces[face], 3,
		    rx, ry, rz, sx, sy,
		    colour, cube.ConstructionStage);
		}
	    }
	else
	    {
	    /**************************************************************
		Cube preview
	    **************************************************************/

	    const double halfSize = cube.size * 0.5;

	    double rx[8], ry[8], rz[8];
	    double sx[8], sy[8];

	    for (int i = 0; i < 8; i++)
		{
		double x = cube.x + ((i & 1) ? halfSize : -halfSize);
		double y = cube.y + ((i & 2) ? halfSize : -halfSize);
		double z = cube.z + ((i & 4) ? halfSize : -halfSize);

		if (cube.RodWidth > 0.0)
		    GetMengerRodVertex(x, y, z, cube.x, cube.y, cube.z, cube.RodWidth, cube.RodDX, cube.RodDY, cube.RodDZ, i);
		else
		    RotateMengerPrimitiveVertex(x, y, z, cube.x, cube.y, cube.z, cube.RotationAxis, cube.RotationAngle);

		Mat.DoTransformation(&rx[i], &ry[i], &rz[i], x - centreX, y - centreY, z - centreZ);

		if (cameraDistance > 0.0)
		    {
		    if (!MengerPerspectiveProject(
			rx[i], ry[i], rz[i],
			0.0, 0.0, cameraDistance,
			width * 0.5, height * 0.5,
			scale, scale, sx[i], sy[i]))
			{
			sx[i] = -1.0e20;
			sy[i] = -1.0e20;
			}
		    }
		else
		    {
		    sx[i] = width * 0.5 + rx[i] * scale;
		    sy[i] = height * 0.5 - ry[i] * scale;
		    }
		}

	    const int faceColours[3] =
		{
		(int)gManp->param[1],
		(int)gManp->param[2],
		(int)gManp->param[3]
		};

	    static const int Faces[6][4] =
		{
		{0, 4, 6, 2},
		{1, 3, 7, 5},
		{0, 1, 5, 4},
		{2, 6, 7, 3},
		{0, 2, 3, 1},
		{4, 5, 7, 6}
		};

	    for (int face = 0; face < 6; face++)
		{
		const int paletteIndex =
		    (gManp->subtype == 17 || gManp->subtype == 18 || gManp->subtype == 20 || gManp->subtype == 21 || gManp->subtype == 24 || gManp->subtype == 25)
		    ? (int)gManp->param[1]
		    : faceColours[face / 2];

		RasteriseFace(
		    Faces[face], 4,
		    rx, ry, rz, sx, sy,
		    paletteIndex, cube.ConstructionStage);
		}
	    }
	}

    /**********************************************************************
	Rasterise spheres into the SAME preview DIB and Z-buffer.
	Positive Z is nearer the viewer, as in DrawMengerSphere().
    **********************************************************************/

    for (size_t sphereIndex = 0; sphereIndex < SphereCount; sphereIndex++)
	{
	const MengerPreviewPrimitive& sphere = Spheres[sphereIndex];
	const double r = sphere.size;

	if (r <= 0.0)
	    continue;

	double rx, ry, rz;
	Mat.DoTransformation(&rx, &ry, &rz,
	    sphere.x - centreX, sphere.y - centreY, sphere.z - centreZ);

	const bool perspective = cameraDistance > 0.0;
	double sx = width * 0.5 + rx * scale;
	double sy = height * 0.5 - ry * scale;
	double radiusX = r * scale, radiusY = r * scale;

	if (perspective)
	    {
	    if (rz + r >= cameraDistance * (1.0 - 1.0e-6))
		continue;

	    const double fCentre = cameraDistance / (cameraDistance - rz);
	    const double fNear = cameraDistance / (cameraDistance - rz - r);

	    sx = width * 0.5 + rx * scale * fCentre;
	    sy = height * 0.5 - ry * scale * fCentre;
	    radiusX = scale * (r * fNear + fabs(rx) * (fNear - fCentre));
	    radiusY = scale * (r * fNear + fabs(ry) * (fNear - fCentre));
	    }

	if (sx + radiusX < 0.0 || sx - radiusX >= width ||
	    sy + radiusY < 0.0 || sy - radiusY >= height)
	    continue;

	const int left = (int)((std::max)(0.0, floor(sx - radiusX)));
	const int right = (int)((std::min)((double)(width - 1), ceil(sx + radiusX)));
	const int top = (int)((std::max)(0.0, floor(sy - radiusY)));
	const int bottom = (int)((std::min)((double)(height - 1), ceil(sy + radiusY)));
	const double radiusSquared = r * r;
	const double invRadius = 1.0 / r;

	const int paletteIndex =
	    (gManp->subtype == 18 || gManp->subtype == 20)
	    ? (int)gManp->param[2]
	    : (int)gManp->param[1];

	RGBTRIPLE sphereColour;

	if (!UseMengerConstructionColours() ||
	    !GetMengerConstructionColour(sphere.ConstructionStage, sphereColour))
	    gManp->OthFn.GetMengerPreviewRGB(paletteIndex, &sphereColour);

	for (int y = top; y <= bottom; y++)
	    {
	    const size_t row = (size_t)(height - 1 - y) * (size_t)Dib.WidthBytes;
	    const double dy = (sy - ((double)y + 0.5)) / scale;
	    const double remaining = radiusSquared - dy * dy;

	    if (!perspective && remaining < 0.0)
		continue;

	    for (int x = left; x <= right; x++)
		{
		double pixelDepth, nx, ny, nz;

		if (perspective)
		    {
		    const double ux = ((double)x + 0.5 - width * 0.5) / scale;
		    const double uy = (height * 0.5 - ((double)y + 0.5)) / scale;

		    if (!MengerPerspectiveSphereSurface(
			rx, ry, rz, r,
			0.0, 0.0, cameraDistance,
			ux, uy,
			pixelDepth, nx, ny, nz))
			continue;
		    }
		else
		    {
		    const double dx = (((double)x + 0.5) - sx) / scale;
		    const double surface = remaining - dx * dx;

		    if (surface < 0.0)
			continue;

		    const double dz = sqrt(surface);
		    pixelDepth = rz + dz;
		    nx = dx * invRadius;
		    ny = dy * invRadius;
		    nz = dz * invRadius;
		    }

		const float pixelZ = (float)pixelDepth;
		const size_t index = (size_t)y * (size_t)width + (size_t)x;

		if (pixelZ <= ZBuffer[index])
		    continue;

		ZBuffer[index] = pixelZ;

		const double brightness = GetMengerBrightness(Light, nx, ny, nz);
		BYTE *pixel = Dib.DibPixels.data() + row + (size_t)x * 3;
		pixel[0] = (BYTE)(sphereColour.rgbtBlue * brightness);
		pixel[1] = (BYTE)(sphereColour.rgbtGreen * brightness);
		pixel[2] = (BYTE)(sphereColour.rgbtRed * brightness);
		}
	    }
	}
    }

/**************************************************************************
    DrawMengerPreviewCube()

    Preserve the diagnostic single-cube preview using the same shared
    face rasteriser as the cached Menger preview.
**************************************************************************/

void DrawMengerPreviewCube(CPreview& Preview, const double Rotation[3], const double Lighting[6], double Perspective)
    {
    const MengerCube Cube = { 0.0, 0.0, 0.0, 2.0 };
    DrawMengerPreviewCubes(Preview, Rotation, Lighting, Perspective, &Cube, 1, NULL, 0);
    }

/**************************************************************************
    DrawMengerFace()

    Render a convex polygon using transformed 3D coordinates
    and projected screen coordinates.

    Supports triangular and quadrilateral faces.

    Perform back-face rejection, directional lighting, polygon
    rasterisation and Z-buffer hidden-surface removal.

    The caller supplies the palette index for the face.
**************************************************************************/

static void DrawMengerFace(CPlot& Plot, CDib *Dib, int width, int height, size_t stride, const double *rx, const double *ry, const double *rz, const double *sx, const double *sy, const int *f, int verticesInFace, double xscale, double yscale, int paletteIndex, int ConstructionStage = -1)
    {
    /**********************************************************************
	Step 1: Calculate the outward surface normal.

	Reject degenerate faces and faces pointing away
	from the viewer.
    **********************************************************************/

    const double ax = rx[f[1]] - rx[f[0]];
    const double ay = ry[f[1]] - ry[f[0]];
    const double az = rz[f[1]] - rz[f[0]];

    const double bx = rx[f[2]] - rx[f[0]];
    const double by = ry[f[2]] - ry[f[0]];
    const double bz = rz[f[2]] - rz[f[0]];

    double nx = ay * bz - az * by;
    double ny = az * bx - ax * bz;
    double nz = ax * by - ay * bx;

    const double length = sqrt(nx * nx + ny * ny + nz * nz);

    if (length <= 0.0)
	return;

    nx /= length;
    ny /= length;
    nz /= length;

    if (CurrentMengerCameraDistance > 0.0)
        {
        const double facing = nx * (CurrentMengerCameraX - rx[f[0]]) +
            ny * (CurrentMengerCameraY - ry[f[0]]) +
            nz * (CurrentMengerCameraDistance - rz[f[0]]);
        if (facing <= 0.0)
            return;
        for (int j = 0; j < verticesInFace; j++)
            if (rz[f[j]] >= CurrentMengerCameraDistance * (1.0 - 1.0e-6))
                return;
        }
    else if (nz <= 0.0)
        return;

    /**********************************************************************
	Step 2: Calculate face lighting.

	The light remains stationary while the object rotates.
	Both polygon faces and spheres use the same light settings.
    **********************************************************************/

    const double brightness = GetMengerBrightness(CurrentMengerLighting, nx, ny, nz);

    RGBTRIPLE faceColour;

    if (!UseMengerConstructionColours() || !GetMengerConstructionColour(ConstructionStage, faceColour))
	{
	if (gManp->subtype == 25 || gManp->subtype == 26)
	    paletteIndex = (int)gManp->param[1];

	Plot.GetRGB(paletteIndex, &faceColour);
	}

    BYTE red = (BYTE)(faceColour.rgbtRed   * brightness);
    BYTE green = (BYTE)(faceColour.rgbtGreen * brightness);
    BYTE blue = (BYTE)(faceColour.rgbtBlue  * brightness);

    /**********************************************************************
	Step 3: Find the projected polygon's bounding rectangle.

	Retain floating-point precision until the coordinates
	have been clipped to the viewing window.
    **********************************************************************/

    double minSX = sx[f[0]], maxSX = sx[f[0]];
    double minSY = sy[f[0]], maxSY = sy[f[0]];

    for (int j = 1; j < verticesInFace; j++)
	{
	minSX = (std::min)(minSX, sx[f[j]]);
	maxSX = (std::max)(maxSX, sx[f[j]]);
	minSY = (std::min)(minSY, sy[f[j]]);
	maxSY = (std::max)(maxSY, sy[f[j]]);
	}

    // Reject faces completely outside the viewing window.
    if (maxSX < 0.0 || minSX >= width ||
	maxSY < 0.0 || minSY >= height)
	return;

    int minX = (int)(std::max)(floor(minSX), 0.0);
    int maxX = (int)(std::min)(ceil(maxSX), (double)(width - 1));
    int minY = (int)(std::max)(floor(minSY), 0.0);
    int maxY = (int)(std::min)(ceil(maxSY), (double)(height - 1));

    /**********************************************************************
	Step 4: Calculate the depth gradients across the face.

	The face is planar, so depth varies linearly with
	projected screen coordinates.
    **********************************************************************/

    if (CurrentMengerCameraDistance <= 0.0 && nz <= 1.0e-12)
        return;

    const double dzdx = (CurrentMengerCameraDistance > 0.0) ? 0.0 : -nx / (nz * xscale);
    const double dzdy = (CurrentMengerCameraDistance > 0.0) ? 0.0 : ny / (nz * yscale);

    // Use the exact projected coordinates of the first vertex.
    const double x0 = sx[f[0]];
    const double y0 = sy[f[0]];
    const double z0 = rz[f[0]];

    /**********************************************************************
	Step 5: Rasterise the convex polygon.

	A point is inside the polygon when all successive
	edge cross products have the same sign.
    **********************************************************************/

    for (int y = minY; y <= maxY; y++)
	{
	const size_t row = stride * (size_t)(height - 1 - y);

	for (int x = minX; x <= maxX; x++)
	    {
	    bool positive = false;
	    bool negative = false;

	    for (int j = 0; j < verticesInFace; j++)
		{
		const int a = f[j];
		const int b = f[(j + 1) % verticesInFace];

		const double cross = (sx[b] - sx[a]) * ((double)y + 0.5 - sy[a]) - (sy[b] - sy[a]) * ((double)x + 0.5 - sx[a]);

		if (cross > 0.0)
		    positive = true;

		if (cross < 0.0)
		    negative = true;
		}

	    if (positive && negative)
		continue;

	    /**************************************************************
		Calculate the depth at the pixel centre.
	    **************************************************************/

            double pixelZ;
            if (CurrentMengerCameraDistance > 0.0)
                {
                const double ux = ((double)x + 0.5 - (width - 1) * 0.5) / xscale;
                const double uy = ((height - 1) * 0.5 - ((double)y + 0.5)) / yscale;
                if (!MengerPerspectivePlaneDepth(nx, ny, nz,
                    rx[f[0]], ry[f[0]], rz[f[0]],
                    CurrentMengerCameraX, CurrentMengerCameraY, CurrentMengerCameraDistance,
                    ux, uy, pixelZ))
                    continue;
                }
            else
                pixelZ = z0 + dzdx * ((double)x + 0.5 - x0) + dzdy * ((double)y + 0.5 - y0);

	    /**************************************************************
		Z-buffer hidden-surface removal.

		Larger Z values are nearer to the viewer.

		Use the existing ManpWIN wpixels array to avoid
		allocating additional Z-buffer memory.
	    **************************************************************/

	    const size_t zIndex =
		(size_t)y * (size_t)width + (size_t)x;

	    const float depth = (float)pixelZ;

	    if (depth <= gManp->wpixels[zIndex])
		continue;

	    gManp->wpixels[zIndex] = depth;

	    BYTE *pixel = Dib->DibPixels.data() + row + (size_t)x * 3;

	    pixel[0] = blue;
	    pixel[1] = green;
	    pixel[2] = red;
	    }
	}
    }

/**************************************************************************
    DrawMengerTetrahedron()

    Define a regular tetrahedron using four vertices.

    Rotate and project the vertices using the shared matrix,
    then render the four triangular faces using the common
    polygon renderer and Z-buffer.
**************************************************************************/

static void DrawMengerTetrahedron(CPlot& Plot, CDib *Dib, int width, int height, const MengerCube& cube, CMatrix& Mat, double viewHor, double viewVert, double viewWidth, double viewRatio)
    {
    if (Dib == NULL || Dib->BitsPerPixel != 24 || Dib->DibPixels.empty())
	return;

    const size_t stride = ComputeWidthBytes((DWORD)width, 24);

    double rx[4], ry[4], rz[4];
    double sx[4], sy[4];

    /**********************************************************************
	Calculate ManpWIN viewport scaling.
    **********************************************************************/

    const double xscale = (double)(width - 1) / (viewWidth * viewRatio);
    const double yscale = (double)(height - 1) / viewWidth;

    /**********************************************************************
	Rotate and project the four tetrahedron vertices.
    **********************************************************************/

    for (int i = 0; i < 4; i++)
	{
	double x = cube.x + tetraVertices[i][0] * cube.size;
	double y = cube.y + tetraVertices[i][1] * cube.size;
	double z = cube.z + tetraVertices[i][2] * cube.size;

	RotateMengerPrimitiveVertex(x, y, z, cube.x, cube.y, cube.z, cube.RotationAxis, cube.RotationAngle);
	Mat.DoTransformation(&rx[i], &ry[i], &rz[i], x, y, z);

        if (CurrentMengerCameraDistance > 0.0)
            {
            if (!MengerPerspectiveProject(rx[i], ry[i], rz[i],
                CurrentMengerCameraX, CurrentMengerCameraY, CurrentMengerCameraDistance,
                (width - 1) * 0.5, (height - 1) * 0.5, xscale, yscale, sx[i], sy[i]))
                { sx[i] = -1.0e20; sy[i] = -1.0e20; }
            }
        else
            {
            sx[i] = (rx[i] - viewHor) * xscale;
            sy[i] = (viewVert + viewWidth - ry[i]) * yscale;
            }
	}

    /**********************************************************************
	Define the four outward-facing triangular faces.
    **********************************************************************/

    static const int faces[4][3] =
	{
	{ 0, 3, 1 },    // First side
	{ 1, 3, 2 },    // Second side
	{ 2, 3, 0 },    // Third side
	{ 0, 1, 2 }     // Base
	};

    /**********************************************************************
	Select the three existing palette colours.

	Reuse the first colour for the base.
    **********************************************************************/

    const int faceColours[4] =
	{
	(int)gManp->param[1],
	(int)gManp->param[2],
	(int)gManp->param[3],
	(int)gManp->param[4]
	};

    /**********************************************************************
	Render the four triangular faces.
    **********************************************************************/

    for (int face = 0; face < 4; face++)
	{
	const int colour = (gManp->subtype == 24) ? (int)gManp->param[1] : faceColours[face];
	DrawMengerFace(Plot, Dib, width, height, stride, rx, ry, rz, sx, sy, tetraFaces[face], 3, xscale, yscale, colour, cube.ConstructionStage);
	}
    }

/**************************************************************************
    DrawMengerTriangularPrism()

    Render a triangular prism using shared geometry.

    Both triangular ends share the base colour.
    The three rectangular sides use separate face colours.

    Generalised constructions use a single palette colour.
**************************************************************************/

static void DrawMengerTriangularPrism(CPlot& Plot, CDib *Dib, int width, int height, const MengerCube& cube, CMatrix& Mat, double viewHor, double viewVert, double viewWidth, double viewRatio)
    {
    if (!Dib || Dib->BitsPerPixel != 24 || Dib->DibPixels.empty())
	return;

    const size_t stride = ComputeWidthBytes((DWORD)width, 24);

    const double xscale = (double)(width - 1) / (viewWidth * viewRatio);
    const double yscale = (double)(height - 1) / viewWidth;

    double rx[6], ry[6], rz[6];
    double sx[6], sy[6];

    // Transform and project all six vertices.

    for (int i = 0; i < 6; i++)
	{
	double x = cube.x + prismVertices[i][0] * cube.size;
	double y = cube.y + prismVertices[i][1] * cube.size;
	double z = cube.z + prismVertices[i][2] * cube.size;

	RotateMengerPrimitiveVertex(x, y, z, cube.x, cube.y, cube.z, cube.RotationAxis, cube.RotationAngle);
	Mat.DoTransformation(&rx[i], &ry[i], &rz[i], x, y, z);

	if (CurrentMengerCameraDistance > 0.0)
	    {
	    if (!MengerPerspectiveProject(rx[i], ry[i], rz[i], CurrentMengerCameraX, CurrentMengerCameraY, CurrentMengerCameraDistance, (width - 1) * 0.5, (height - 1) * 0.5, xscale, yscale, sx[i], sy[i]))
		{
		sx[i] = -1.0e20;
		sy[i] = -1.0e20;
		}
	    }
	else
	    {
	    sx[i] = (rx[i] - viewHor) * xscale;
	    sy[i] = (viewVert + viewWidth - ry[i]) * yscale;
	    }
	}

    // Render both triangular ends and three rectangular sides.

    for (int face = 0; face < 5; face++)
	{
	const int colour = (gManp->subtype == 24) ?
	    (int)gManp->param[1] :
	    (int)gManp->param[prismColourIndices[face]];

	DrawMengerFace(Plot, Dib, width, height, stride, rx, ry, rz, sx, sy, prismFaces[face], prismFaceSizes[face], xscale, yscale, colour, cube.ConstructionStage);
	}
    }

/**************************************************************************
    Render a regular polyhedron using the common polygon renderer
**************************************************************************/

static void DrawMengerPolyhedron(CPlot& Plot, CDib *Dib, int width, int height, const MengerCube& cube, CMatrix& Mat, double viewHor, double viewVert, double viewWidth, double viewRatio, const MengerPolyhedron& poly)
    {
    if (!Dib || Dib->BitsPerPixel != 24 || Dib->DibPixels.empty())
	return;

    const size_t stride = ComputeWidthBytes(width, Dib->BitsPerPixel);
    const double xscale = (width - 1) / (viewWidth * viewRatio);
    const double yscale = (height - 1) / viewWidth;

    double rx[20], ry[20], rz[20], sx[20], sy[20];

    // Transform and project the vertices
    for (int i = 0; i < poly.vertexCount; i++)
	{
	double x = cube.x + poly.vertices[i][0] * cube.size;
	double y = cube.y + poly.vertices[i][1] * cube.size;
	double z = cube.z + poly.vertices[i][2] * cube.size;

	RotateMengerPrimitiveVertex(x, y, z, cube.x, cube.y, cube.z, cube.RotationAxis, cube.RotationAngle);
	Mat.DoTransformation(&rx[i], &ry[i], &rz[i], x, y, z);

        if (CurrentMengerCameraDistance > 0.0)
            {
            if (!MengerPerspectiveProject(rx[i], ry[i], rz[i],
                CurrentMengerCameraX, CurrentMengerCameraY, CurrentMengerCameraDistance,
                (width - 1) * 0.5, (height - 1) * 0.5, xscale, yscale, sx[i], sy[i]))
                { sx[i] = -1.0e20; sy[i] = -1.0e20; }
            }
        else
            {
            sx[i] = (rx[i] - viewHor) * xscale;
            sy[i] = (viewVert + viewWidth - ry[i]) * yscale;
            }
	}

    // Render the polygonal faces
    for (int face = 0; face < poly.faceCount; face++)
	{
	const int colour = (gManp->subtype == 24) ? (int)gManp->param[1] : (int)gManp->param[1 + face % poly.colourCount];
	DrawMengerFace(Plot, Dib, width, height, stride, rx, ry, rz, sx, sy, poly.faces[face], poly.verticesPerFace, xscale, yscale, colour, cube.ConstructionStage);
	}
    }

/**************************************************************************
    DrawMengerPyramid()

    Render a square-based pyramid using shared geometry.

    Rotate and project the five vertices, then render the
    four triangular sides and square base using the common
    polygon renderer.

    Geometry is shared with the interactive preview.
**************************************************************************/

static void DrawMengerPyramid(CPlot& Plot, CDib *Dib, int width, int height, const MengerCube& cube, CMatrix& Mat, double viewHor, double viewVert, double viewWidth, double viewRatio)
    {
    if (Dib == NULL || Dib->BitsPerPixel != 24 || Dib->DibPixels.empty())
	return;

    const size_t stride = ComputeWidthBytes((DWORD)width, 24);

    double rx[5], ry[5], rz[5];
    double sx[5], sy[5];

    const double xscale = (double)(width - 1) / (viewWidth * viewRatio);
    const double yscale = (double)(height - 1) / viewWidth;

    // Rotate and project the shared pyramid vertices.

    for (int i = 0; i < 5; i++)
	{
	double x = cube.x + pyramidVertices[i][0] * cube.size;
	double y = cube.y + pyramidVertices[i][1] * cube.size;
	double z = cube.z + pyramidVertices[i][2] * cube.size;

	RotateMengerPrimitiveVertex(x, y, z, cube.x, cube.y, cube.z, cube.RotationAxis, cube.RotationAngle);
	Mat.DoTransformation(&rx[i], &ry[i], &rz[i], x, y, z);

	if (CurrentMengerCameraDistance > 0.0)
	    {
	    if (!MengerPerspectiveProject(rx[i], ry[i], rz[i], CurrentMengerCameraX, CurrentMengerCameraY, CurrentMengerCameraDistance, (width - 1) * 0.5, (height - 1) * 0.5, xscale, yscale, sx[i], sy[i]))
		{
		sx[i] = -1.0e20;
		sy[i] = -1.0e20;
		}
	    }
	else
	    {
	    sx[i] = (rx[i] - viewHor) * xscale;
	    sy[i] = (viewVert + viewWidth - ry[i]) * yscale;
	    }
	}

    // Select the five palette colours.

    const int faceColours[5] = { (int)gManp->param[1], (int)gManp->param[2], (int)gManp->param[3], (int)gManp->param[4], (int)gManp->param[5] };

    // Render the shared pyramid faces.
    for (int face = 0; face < 5; face++)
	{
	const int colour = (gManp->subtype == 24) ? (int)gManp->param[1] : faceColours[face];
	DrawMengerFace(Plot, Dib, width, height, stride, rx, ry, rz, sx, sy, pyramidFaces[face], pyramidFaceSizes[face], xscale, yscale, colour, cube.ConstructionStage);
	}
    }

/**************************************************************************
    DrawMengerBox()

    Define, rotate and project the eight vertices of a rectangular box.

    Pass each of its six quadrilateral faces to the common
    polygon renderer for lighting, rasterisation and Z-buffer
    hidden-surface removal.
**************************************************************************/

static void DrawMengerBox(CPlot& Plot, CDib *Dib, int width, int height, const MengerBox& box, CMatrix& Mat, double viewHor, double viewVert, double viewWidth, double viewRatio)
    {
    if (Dib == NULL || Dib->BitsPerPixel != 24 || Dib->DibPixels.empty())
        return;

    const size_t stride = ComputeWidthBytes((DWORD)width, 24);

    double rx[8], ry[8], rz[8];
    double sx[8], sy[8];

    /**********************************************************************
        Step 1: Calculate ManpWIN viewport scaling.
    **********************************************************************/

    const double xscale = (double)(width - 1) / (viewWidth * viewRatio);
    const double yscale = (double)(height - 1) / viewWidth;

    /**********************************************************************
        Step 2: Rotate and project the eight box corners.
    **********************************************************************/

    const double halfX = box.sizeX * 0.5, halfY = box.sizeY * 0.5, halfZ = box.sizeZ * 0.5;

    for (int i = 0; i < 8; i++)
        {
	double x = box.x + ((i & 1) ? halfX : -halfX);
	double y = box.y + ((i & 2) ? halfY : -halfY);
	double z = box.z + ((i & 4) ? halfZ : -halfZ);

	if (box.RodWidth > 0.0)
	    GetMengerRodVertex(x, y, z, box.x, box.y, box.z, box.RodWidth, box.RodDX, box.RodDY, box.RodDZ, i);
	else
	    RotateMengerPrimitiveVertex(x, y, z, box.x, box.y, box.z, box.RotationAxis, box.RotationAngle);

	Mat.DoTransformation(&rx[i], &ry[i], &rz[i], x, y, z);

        if (CurrentMengerCameraDistance > 0.0)
            {
            if (!MengerPerspectiveProject(rx[i], ry[i], rz[i],
                CurrentMengerCameraX, CurrentMengerCameraY, CurrentMengerCameraDistance,
                (width - 1) * 0.5, (height - 1) * 0.5, xscale, yscale, sx[i], sy[i]))
                { sx[i] = -1.0e20; sy[i] = -1.0e20; }
            }
        else
            {
            sx[i] = (rx[i] - viewHor) * xscale;
            sy[i] = (viewVert + viewWidth - ry[i]) * yscale;
            }
        }

    /**********************************************************************
        Step 3: Define the six outward-facing quadrilateral faces.
    **********************************************************************/

    static const int faces[6][4] =
        {
        {0, 4, 6, 2},  // Left
        {1, 3, 7, 5},  // Right
        {0, 1, 5, 4},  // Bottom
        {2, 6, 7, 3},  // Top
        {0, 2, 3, 1},  // Back
        {4, 5, 7, 6}   // Front
        };

    /**********************************************************************
        Step 4: Select the three face colours.
    **********************************************************************/

    const int faceColours[3] = { (int)gManp->param[1], (int)gManp->param[2], (int)gManp->param[3] };

    /**********************************************************************
        Step 5: Render the six box faces using the common renderer.
    **********************************************************************/

    for (int face = 0; face < 6; face++)
	{
	// Subtype 18 uses one colour for every cube face.
	// Other subtypes retain their three independent face colours.
	const int colour = (gManp->subtype == 17 || gManp->subtype == 18 || gManp->subtype == 20 || gManp->subtype == 21 || gManp->subtype == 24) ? (int)gManp->param[1] : faceColours[face / 2];

	DrawMengerFace(Plot, Dib, width, height, stride, rx, ry, rz, sx, sy, faces[face], 4, xscale, yscale, colour, box.ConstructionStage);
	}
    }

/**************************************************************************
    DrawMengerCube()

    Use the common box renderer with three equal dimensions.
**************************************************************************/

static void DrawMengerCube(CPlot& Plot, CDib *Dib, int width, int height, const MengerCube& cube, CMatrix& Mat, double viewHor, double viewVert, double viewWidth, double viewRatio)
    {
    const MengerBox box = { cube.x, cube.y, cube.z, cube.size, cube.size, cube.size, cube.ConstructionStage, cube.RotationAxis, cube.RotationAngle, cube.RodWidth, cube.RodDX, cube.RodDY, cube.RodDZ };

    DrawMengerBox(Plot, Dib, width, height, box, Mat, viewHor, viewVert, viewWidth, viewRatio);
    }

/**************************************************************************
    DrawMengerSphere()

    Render a solid sphere using its mathematical surface.
    Calculate the surface depth and smooth lighting for each pixel.
    Use the existing Z-buffer for hidden-surface removal.
**************************************************************************/

static void DrawMengerSphere(CPlot& Plot, CDib *Dib, int width, int height, double cx, double cy, double cz, double radius, CMatrix& Mat, double viewHor, double viewVert, double viewWidth, double viewRatio, int ConstructionStage = -1)
    {
    if (Dib == NULL || Dib->BitsPerPixel != 24 || Dib->DibPixels.empty() || radius <= 0.0)
	return;

    const size_t stride = ComputeWidthBytes((DWORD)width, 24);
    const double xscale = (double)(width - 1) / (viewWidth * viewRatio);
    const double yscale = (double)(height - 1) / viewWidth;

    // Rotate the centre of the sphere.
    double rx, ry, rz;
    Mat.DoTransformation(&rx, &ry, &rz, cx, cy, cz);

    const bool perspective = CurrentMengerCameraDistance > 0.0;
    double sx = (rx - viewHor) * xscale;
    double sy = (viewVert + viewWidth - ry) * yscale;
    double radiusX = radius * xscale;
    double radiusY = radius * yscale;

    if (perspective)
        {
        const double distance = CurrentMengerCameraDistance;
        if (rz + radius >= distance * (1.0 - 1.0e-6))
            return;
        const double fCentre = distance / (distance - rz);
        const double fNear = distance / (distance - rz - radius);
        const double dx = rx - CurrentMengerCameraX;
        const double dy = ry - CurrentMengerCameraY;
        sx = (width - 1) * 0.5 + dx * xscale * fCentre;
        sy = (height - 1) * 0.5 - dy * yscale * fCentre;
        radiusX = xscale * (radius * fNear + fabs(dx) * (fNear - fCentre));
        radiusY = yscale * (radius * fNear + fabs(dy) * (fNear - fCentre));
        }

    if (sx + radiusX < 0.0 || sx - radiusX >= width || sy + radiusY < 0.0 || sy - radiusY >= height)
        return;

    const int minX = (int)(std::max)(floor(sx - radiusX), 0.0);
    const int maxX = (int)(std::min)(ceil(sx + radiusX), (double)(width - 1));
    const int minY = (int)(std::max)(floor(sy - radiusY), 0.0);
    const int maxY = (int)(std::min)(ceil(sy + radiusY), (double)(height - 1));

    const double radiusSquared = radius * radius;
    const double invRadius = 1.0 / radius;
    const int sphereColour = (gManp->subtype == 18 || gManp->subtype == 20) ? (int)gManp->param[2] : (int)gManp->param[1];

    RGBTRIPLE colour;

    if (!UseMengerConstructionColours() || !GetMengerConstructionColour(ConstructionStage, colour))
	Plot.GetRGB(sphereColour, &colour);

    for (int y = minY; y <= maxY; y++)
        {
        const double dy = (sy - ((double)y + 0.5)) / yscale;
        const double remaining = radiusSquared - dy * dy;
        if (!perspective && remaining < 0.0)
            continue;

        const size_t row = stride * (size_t)(height - 1 - y);
        for (int x = minX; x <= maxX; x++)
            {
            double pixelDepth, nx, ny, nz;
            if (perspective)
                {
                const double ux = ((double)x + 0.5 - (width - 1) * 0.5) / xscale;
                const double uy = ((height - 1) * 0.5 - ((double)y + 0.5)) / yscale;
                if (!MengerPerspectiveSphereSurface(rx, ry, rz, radius,
                    CurrentMengerCameraX, CurrentMengerCameraY, CurrentMengerCameraDistance,
                    ux, uy, pixelDepth, nx, ny, nz))
                    continue;
                }
            else
                {
                const double dx = ((double)x + 0.5 - sx) / xscale;
                const double surface = remaining - dx * dx;
                if (surface < 0.0)
                    continue;
                const double dz = sqrt(surface);
                pixelDepth = rz + dz;
                nx = dx * invRadius;
                ny = dy * invRadius;
                nz = dz * invRadius;
                }

            const float pixelZ = (float)pixelDepth;
            const size_t zIndex = (size_t)y * (size_t)width + (size_t)x;
            if (pixelZ <= gManp->wpixels[zIndex])
                continue;
            gManp->wpixels[zIndex] = pixelZ;

            const double brightness = GetMengerBrightness(CurrentMengerLighting, nx, ny, nz);
            BYTE *pixel = Dib->DibPixels.data() + row + (size_t)x * 3;
            pixel[0] = (BYTE)(colour.rgbtBlue * brightness);
            pixel[1] = (BYTE)(colour.rgbtGreen * brightness);
            pixel[2] = (BYTE)(colour.rgbtRed * brightness);
            }
        }
    }

/**************************************************************************
    LoadGenericMengerParams()

    Transfer the mathematical database parameters into the
    independent generic Menger construction engine.
**************************************************************************/

static GenericMengerParams LoadGenericMengerParams(int depth)
    {
    GenericMengerParams Params;

    Params.RecursionDepth = depth;
    Params.FaceColour = (int)gManp->param[1];
    Params.CentralObjectType = (int)gManp->param[2];
    Params.ChildObjectType = (int)gManp->param[3];
    Params.ChildArrangement = (int)gManp->param[4];
    Params.ChildScale = gManp->param[5];
    Params.ReductionFactor = gManp->param[6];
    Params.ChildSpacing = gManp->param[7];
    Params.CentralObjectRule = (int)gManp->param[8];
    Params.ColourMode = (int)gManp->param[9];

    return Params;
    }

/**************************************************************************
    GetGenericMengerColourIndex()

    Select the construction colour for a generic Menger primitive.

    0 - Normal palette colour
    1 - Construction scale level
    2 - Child direction
    3 - Primitive object type
    4 - Construction stage

    Shared by the main renderer and interactive preview.

    Negative indices select normal palette colouring.
**************************************************************************/

static int GetGenericMengerColourIndex(const GenericMengerPrimitive& Primitive, int ColourMode)
    {
    switch (ColourMode)
        {
        case 1:
            return Primitive.ScaleLevel;

        case 2:
            return Primitive.ChildDirection + 1;

        case 3:
            return Primitive.ObjectType - 1;

        case 4:
            return Primitive.ConstructionStage;

        default:
            return -1;
        }
    }

/**************************************************************************
    GetGenericMengerConstructionIndex()

    Convert subtype 24 colour mode into a shared construction colour index.

    Mode:
	0 - Normal palette
	1 - Scale level
	2 - Immediate child direction
	3 - Root branch direction
	4 - Construction stage

    Negative return values mean "use normal palette colouring".
**************************************************************************/

static int GetGenericMengerConstructionIndex(const GenericMengerParams& Params,
    const GenericMengerPrimitive& Primitive)
    {
    switch (Params.ColourMode)
	{
	case 0:     // Normal palette
	    return -1;

	case 1:     // Scale level
	    return Primitive.ScaleLevel;

	case 2:     // Immediate child direction
	    return Primitive.ChildDirection + 1;

	case 3:     // Root branch direction
	    return Primitive.RootDirection + 1;

	case 4:     // Construction stage
	    return Primitive.ConstructionStage;

	default:
	    return Primitive.ScaleLevel;
	}
    }

/**************************************************************************
    Validate the mathematical parameters for subtype 25.

    Return nullptr if all parameters are valid.
**************************************************************************/

static const char *ValidateRotatedRecursiveParams()
    {
    if (!std::isfinite(gManp->param[2]))
	return "Rotation Angle must be finite.";

    if (!std::isfinite(gManp->param[3]) || gManp->param[3] <= 0.0 || gManp->param[3] > 1.0)
	return "Size Reduction must be greater than zero and no greater than 1.0.";

    if (!std::isfinite(gManp->param[4]) || gManp->param[4] <= 0.0)
	return "Object Scale must be finite and greater than zero.";

    if (!std::isfinite(gManp->param[5]) || gManp->param[5] <= 0.0)
	return "Initial Spiral Radius must be finite and greater than zero.";

    if (!std::isfinite(gManp->param[6]) || gManp->param[6] <= 0.0)
	return "Cube Half Extent must be finite and greater than zero.";

    if (!std::isfinite(gManp->param[7]) || gManp->param[7] < 1.0 || gManp->param[7] > 12.0)
	return "Spiral Arms must be between 1 and 12.";

    if (!std::isfinite(gManp->param[8]) || gManp->param[8] < 1.0 || gManp->param[8] > 8.0)
	return "Object Type must be between 1 and 8.";

    if (!std::isfinite(gManp->param[9]) || gManp->param[9] < 0.0 || gManp->param[9] > 4.0)
	return "Colour Mode must be between 0 and 4.";

    return nullptr;
    }

/**************************************************************************
    GenerateRotatedRecursiveConstruction()

    Construct four spiral arms on each of the six faces
    of an imaginary cube.

    Each successive square is rotated and reduced in size.
    Its four corners define the positions of the solid cubes.
**************************************************************************/

template <typename CubeFn, typename SphereFn>
static bool GenerateRotatedRecursiveConstruction(int depth, CubeFn& RenderCube, SphereFn& RenderSphere)
    {
    if (ValidateRotatedRecursiveParams() != nullptr)
	return false;

    const double HalfExtent = gManp->param[6];
    const int Steps = depth * 8 + 1;
    const double Angle = gManp->param[2] * 0.017453292519943295;
    const double Reduction = gManp->param[3];
    const double InitialRadius = gManp->param[5];
    const double CubeScale = gManp->param[4];
    const int Arms = (int)gManp->param[7];
    const int ObjectType = (int)gManp->param[8];
    const int ColourMode = (int)gManp->param[9];

    // Local U, V and normal vectors for the six cube faces.
    static const double FaceAxes[6][3][3] =
	{
	{{0,1,0}, {0,0,1}, { 1,0,0}},
	{{0,1,0}, {0,0,-1},{-1,0,0}},
	{{0,0,1}, {1,0,0}, {0, 1,0}},
	{{0,0,1}, {-1,0,0},{0,-1,0}},
	{{1,0,0}, {0,1,0}, {0,0, 1}},
	{{1,0,0}, {0,-1,0},{0,0,-1}}
	};

    double Corners[12][2];

    if (Arms == 4)
	{
	// Preserve the original four-arm construction exactly.
	Corners[0][0] = -1.0; Corners[0][1] = -1.0;
	Corners[1][0] = 1.0; Corners[1][1] = -1.0;
	Corners[2][0] = 1.0; Corners[2][1] = 1.0;
	Corners[3][0] = -1.0; Corners[3][1] = 1.0;
	}
    else
	{
	const double SpiralPi = 3.14159265358979323846;

	for (int arm = 0; arm < Arms; arm++)
	    {
	    const double theta = -3.0 * SpiralPi / 4.0 + arm * 2.0 * SpiralPi / Arms;

	    Corners[arm][0] = sqrt(2.0) * cos(theta);
	    Corners[arm][1] = sqrt(2.0) * sin(theta);
	    }
	}

    double Radius = InitialRadius;

    for (int step = 0; step < Steps; step++)
	{
	const double c = cos(step * Angle);
	const double s = sin(step * Angle);
	const double CubeSize = Radius * CubeScale;

	for (int face = 0; face < 6; face++)
	    {
	    const double *U = FaceAxes[face][0];
	    const double *V = FaceAxes[face][1];
	    const double *N = FaceAxes[face][2];

	    for (int arm = 0; arm < Arms; arm++) 
		{
		const double u = Radius * (Corners[arm][0] * c - Corners[arm][1] * s);
		const double v = Radius * (Corners[arm][0] * s + Corners[arm][1] * c);

		const double x = HalfExtent * N[0] + u * U[0] + v * V[0];
		const double y = HalfExtent * N[1] + u * U[1] + v * V[1];
		const double z = HalfExtent * N[2] + u * U[2] + v * V[2];

		int ConstructionIndex;

		switch (ColourMode)
		    {
		    case 0:     // Normal palette
			ConstructionIndex = -1;
			break;

		    case 1:     // Spiral arm
			ConstructionIndex = arm;
			break;

		    case 2:     // Cube face
			ConstructionIndex = face;
			break;

		    case 3:     // Spiral step
			ConstructionIndex = step;
			break;

		    case 4:     // Combined face and spiral arm
			ConstructionIndex = face * 2 + arm;
			break;

		    default:
			ConstructionIndex = -1;
			break;
		    }

		if (ObjectType == 2)
		    {
		    if (!RenderSphere(x, y, z, CubeSize * 0.5, ConstructionIndex))
			return false;
		    }
		else
		    {
		    const MengerCube Cube = { x, y, z, CubeSize, ConstructionIndex, ObjectType };

		    if (!RenderCube(Cube))
			return false;
		    }
		}
	    }

	Radius *= Reduction;
	}

    return true;
    }

/**************************************************************************
    Validate the parameters for subtype 26.
**************************************************************************/

static const char *ValidateCurvedSpiralParams()
    {
    for (int i = 0; i < 10; i++)
        {
        if (!std::isfinite(gManp->param[i]))
            return "All parameters must be finite.";
        }

    if (gManp->param[3] <= 0.0 || gManp->param[3] > 1.0)
        return "Size Reduction must be greater than zero and no greater than 1.0.";

    if (gManp->param[4] <= 0.0)
        return "Object Scale must be greater than zero.";

    if (gManp->param[5] < 1.0 || gManp->param[5] > 8.0)
        return "Object Type must be between 1 and 8.";

    if (gManp->param[9] < 0.0 || gManp->param[9] > 4.0)
        return "Colour Mode must be between 0 and 4.";

    return nullptr;
    }

/**************************************************************************
    Calculate the number of spiral steps between connected primitives.

    Positive thickness connects successive primitives on the same arm.
    Negative thickness connects neighbouring arms approximately radially.
**************************************************************************/

static int GetCurvedSpiralRodStep(int Steps)
    {
    if (gManp->param[7] == 0.0)
	return Steps;

    if (gManp->param[7] > 0.0)
	return 1;

    const double Angle = fabs(std::remainder(gManp->param[2], 360.0));

    if (Angle < 1.0e-12)
	return Steps;

    const double Offset = floor(90.0 / Angle + 0.5);

    if (Offset >= Steps)
	return Steps;

    return (Offset < 1.0) ? 1 : (int)Offset;
    }

/**************************************************************************
    GenerateCurvedSpiralConstruction()

    Generate four shrinking spiral arms on each of six cube faces.
    Displace the spiral along the local face normal to produce
    inward or outward curvature.

    Shared by the main renderer and interactive preview.
**************************************************************************/

template <typename CubeFn, typename SphereFn>
static bool GenerateCurvedSpiralConstruction(int depth, CubeFn& RenderCube, SphereFn& RenderSphere)
    {
    if (ValidateCurvedSpiralParams() != nullptr)
	return false;

    const double SpiralPi = 3.14159265358979323846;
    const double HalfExtent = 2.0;
    const double InitialRadius = 1.75;
    const int Arms = 4;
    const int Steps = depth * 8 + 1;

    const double Angle = gManp->param[2] * SpiralPi / 180.0;
    const double PrimitiveRotation = gManp->param[6] * SpiralPi / 180.0;
    const double RodThickness = gManp->param[7];
    const double Reduction = gManp->param[3];
    const double ObjectScale = gManp->param[4];
    const int ObjectType = (int)gManp->param[5];
    const double Curvature = gManp->param[8];
    const int ColourMode = (int)gManp->param[9];

    static const double FaceAxes[6][3][3] =
	{
	{{0,1,0}, {0,0,1}, { 1,0,0}},
	{{0,1,0}, {0,0,-1},{-1,0,0}},
	{{0,0,1}, {1,0,0}, {0, 1,0}},
	{{0,0,1}, {-1,0,0},{0,-1,0}},
	{{1,0,0}, {0,1,0}, {0,0, 1}},
	{{1,0,0}, {0,-1,0},{0,0,-1}}
	};

    static const double Corners[4][2] =
	{
	{-1.0,-1.0},
	{ 1.0,-1.0},
	{ 1.0, 1.0},
	{-1.0, 1.0}
	};

    const int RodStep = GetCurvedSpiralRodStep(Steps);
    const int ArmOffset = (std::remainder(gManp->param[2], 360.0) >= 0.0) ? 1 : 3;

    std::vector<Vec3d> SpiralCentres(Steps * 6 * Arms);
    
    double Radius = InitialRadius;

    for (int step = 0; step < Steps; step++)
	{
	const double c = cos(step * Angle);
	const double s = sin(step * Angle);
	const double ObjectSize = Radius * ObjectScale;

	const double RelativeRadius = Radius / InitialRadius;
	const double NormalOffset =
	    HalfExtent + Curvature * (1.0 - RelativeRadius * RelativeRadius);

	for (int face = 0; face < 6; face++)
	    {
	    const double *U = FaceAxes[face][0];
	    const double *V = FaceAxes[face][1];
	    const double *N = FaceAxes[face][2];

	    for (int arm = 0; arm < Arms; arm++)
		{
		const double u = Radius * (Corners[arm][0] * c - Corners[arm][1] * s);
		const double v = Radius * (Corners[arm][0] * s + Corners[arm][1] * c);

		const double x = NormalOffset * N[0] + u * U[0] + v * V[0];
		const double y = NormalOffset * N[1] + u * U[1] + v * V[1];
		const double z = NormalOffset * N[2] + u * U[2] + v * V[2];

		int ConstructionIndex = -1;

		switch (ColourMode)
		    {
		    case 1:
			ConstructionIndex = arm;
			break;
		    case 2:
			ConstructionIndex = face;
			break;
		    case 3:
			ConstructionIndex = step;
			break;
		    case 4:
			ConstructionIndex = face * 2 + arm;
			break;
		    }
		if (ObjectType == 2)
		    {
		    if (!RenderSphere(x, y, z, ObjectSize * 0.5, ConstructionIndex))
			return false;
		    }
		else
		    {
		    const MengerCube Cube = { x, y, z, ObjectSize, ConstructionIndex, ObjectType, face, step * PrimitiveRotation };

		    if (!RenderCube(Cube))
			return false;
		    }

		// Connect successive primitives or neighbouring spiral arms.

		const Vec3d Centre(x, y, z);

		const int CentreIndex = (step * 6 + face) * Arms + arm;

		SpiralCentres[CentreIndex] = Centre;

		if (RodThickness != 0.0 && step >= RodStep)
		    {
		    const int PreviousStep = step - RodStep;

		    const int PreviousArm = (RodThickness > 0.0) ?
			arm : (arm + ArmOffset) % Arms;

		    const int PreviousIndex = (PreviousStep * 6 + face) * Arms + PreviousArm;

		    const Vec3d Previous = SpiralCentres[PreviousIndex];
		    const Vec3d Direction = Centre - Previous;
		    const Vec3d Midpoint = (Centre + Previous) * 0.5;

		    const double RodWidth = ObjectSize * fabs(RodThickness);
		    const double RodLength = LengthVec3d(Direction);

		    MengerCube Rod =
			{
			Midpoint.x, Midpoint.y, Midpoint.z,
			sqrt(RodLength * RodLength + 2.0 * RodWidth * RodWidth),
			ConstructionIndex,
			1
			};

		    Rod.RodWidth = RodWidth;
		    Rod.RodDX = Direction.x;
		    Rod.RodDY = Direction.y;
		    Rod.RodDZ = Direction.z;

		    if (!RenderCube(Rod))
			return false;
		    }
		}
	    }

	Radius *= Reduction;
	}

    return true;
    }

/**************************************************************************
    GenerateMengerGeometry()

    Common geometry dispatcher for all Menger subtypes.

    Both normal rendering and the preview will use this function.
    The callbacks determine whether primitives are drawn or cached.

    All subtype-specific generation rules are maintained here.
**************************************************************************/

template <typename CubeFn, typename SphereFn>
static bool GenerateMengerGeometry(int subtype, int depth, CubeFn& RenderCube, SphereFn& RenderSphere)
    {
    if (subtype == 26)
	return GenerateCurvedSpiralConstruction(depth, RenderCube, RenderSphere);
    if (subtype == 25)
	return GenerateRotatedRecursiveConstruction(depth, RenderCube, RenderSphere);
    if (subtype == 20)
	{
	// Preserve the enlarged root geometry used by ManpWIN.

	const int stage = (depth > 6) ? 6 : depth;
	const double previewScale = 5.0;
	const double rootSize = 2.0 * previewScale;

	const double Mode = gManp->param[3];
	const int ColourMode = (Mode == 2.0 || Mode == 3.0 || Mode == 4.0) ? (int)Mode : 1;

	return GenerateBourkeSphereCube20(0.0, 0.0, 0.0, rootSize, stage, RenderCube, RenderSphere, 0, ColourMode);
	}
    else if (subtype == 19)
	{
	return GenerateIteratedTetrahedralSphere(0.0, 0.0, 0.0, 2.0, depth, RenderSphere);
	}
    else if (subtype == 21)
	{
	const int stage = (depth > 6) ? 6 : depth;
	const double factor = gManp->param[2];
	const double axisSpacing = gManp->param[3];

	const double Mode = gManp->param[4];
	const int ColourMode = (Mode == 2.0 || Mode == 3.0 || Mode == 4.0) ? (int)Mode : 1;

	return GenerateBourkeCubeOnly21(0.0, 0.0, 0.0, 10.0, stage, factor, axisSpacing, RenderCube, 0, ColourMode);
	}
    else if (subtype == 22)
	{
	const int stage = (depth > 6) ? 6 : depth;
	const double factor = gManp->param[4];
	const double axisSpacing = gManp->param[5];

	const double Mode = gManp->param[6];
	const int ColourMode = (Mode == 2.0 || Mode == 3.0 || Mode == 4.0) ? (int)Mode : 1;

	return GenerateBourkeCubeOnly22(0.0, 0.0, 0.0, 10.0, stage, factor, axisSpacing, RenderCube, -1, false, 0, ColourMode);
	}
    else if (subtype == 23)
	{
	const int stage = (depth > 7) ? 7 : depth;
	const double factor = gManp->param[4];
	const double axisSpacing = gManp->param[5];

	const double Mode = gManp->param[6];
	const int ColourMode = (Mode == 2.0 || Mode == 3.0 || Mode == 4.0) ? (int)Mode : 1;

	return GenerateBourkeCubic23(0.0, 0.0, 0.0, 8.0, stage, factor, axisSpacing, RenderCube, 0, ColourMode);
	}
    else if (subtype == 24)
	{
	const GenericMengerParams Params = LoadGenericMengerParams(depth);

	// Currently support cubes, spheres and tetrahedra.
	if (Params.CentralObjectType > 8 || Params.ChildObjectType > 8)
	    return false;

	size_t Count = 0;

	if (!CountGenericMengerPrimitives(Params, Count) || Count > 10000000)
	    return false;

	// Supply both rendering callbacks to the generic construction engine.
	struct RenderContext
	    {
	    CubeFn* Cube;
	    SphereFn* Sphere;
	    GenericMengerParams Params;
	    };

	RenderContext Callbacks = { &RenderCube, &RenderSphere, Params };

	/**********************************************************************
	    Convert generic primitives into ManpWIN rendering primitives.

	    Generic size represents the full object width.
	    Cubes use edge length; spheres use half that value as radius.

	    Select the construction colour before dispatching the primitive
	    to either the main renderer or interactive preview.
	**********************************************************************/

	auto RenderPrimitive = [](const GenericMengerPrimitive& Primitive, void* Context) -> bool
	    {
	    RenderContext* Callback = static_cast<RenderContext*>(Context);

	    const double RootSize = 8.0;

	    const double x = Primitive.x * RootSize;
	    const double y = Primitive.y * RootSize;
	    const double z = Primitive.z * RootSize;
	    const double size = Primitive.size * RootSize;

	    const int ConstructionIndex =
		GetGenericMengerConstructionIndex(Callback->Params, Primitive);

	    switch (Primitive.ObjectType)
		{
		case 1:		// Cube
		case 3:		// Tetrahedron
		case 4:		// Octahedron
		case 5:		// Icosahedron
		case 6:		// Dodecahedron
		case 7:		// Square-based pyramid
		case 8:		// Triangular prism
		{
		const MengerCube cube =
		    {
		    x, y, z,
		    size,
		    ConstructionIndex,
		    Primitive.ObjectType
		    };

		return (*Callback->Cube)(cube);
		}

		case 2:     // Sphere
		    return (*Callback->Sphere)(x, y, z, size * 0.5, ConstructionIndex);

		default:
		    return false;
		}
	    };

	return GenerateGenericMenger(Params, RenderPrimitive, &Callbacks);
	}
    else if (subtype == 18)
	{
	const int stage = (depth > 6) ? 6 : depth;
	const double Mode = gManp->param[3];
	const int ColourMode = (Mode == 2.0 || Mode == 3.0 || Mode == 4.0) ? (int)Mode : 1;

	return GenerateBourkeSphereCubePrimitive(0.0, 0.0, 0.0, 2.0, stage, RenderCube, RenderSphere, 0, ColourMode);
	}
    else if (subtype == 17)
	{
	const double Mode = gManp->param[2];
	const int ColourMode = (Mode == 2.0 || Mode == 3.0 || Mode == 4.0) ? (int)Mode : 1;

	return GenerateTetrahedralSphereTree(0.0, 0.0, 0.0, 2.0, depth, RenderSphere, ColourMode);
	}
    else if (subtype == 14)
	{
	const double Mode = gManp->param[4];
	const int ColourMode = (Mode == 2.0 || Mode == 3.0 || Mode == 4.0) ? (int)Mode : 1;

	return GenerateGalenaPrimitive(0.0, 0.0, 0.0, 2.0, depth, RenderCube, ColourMode);
	}
    else if (subtype == 16)
	{
	const double Mode = gManp->param[2];
	const int ColourMode = (Mode == 2.0 || Mode == 3.0 || Mode == 4.0) ? (int)Mode : 1;

	return GenerateSpherePrimitive(0.0, 0.0, 0.0, 2.0, depth, RenderCube, ColourMode);
	}

    int ColourMode = 1;

    if ((subtype >= 0 && subtype <= 13) || subtype == 15) 
	{
	const int index = MengerSpecific[subtype].numparams - 1;
	const double Mode = gManp->param[index];

	if (Mode == 2.0 || Mode == 3.0 || Mode == 4.0)
	    ColourMode = (int)Mode;
	}

    return GenerateMengerLevel(0.0, 0.0, 0.0, 2.0, depth, subtype, RenderCube, -1, 0, ColourMode); 
    }

/**************************************************************************
    Menger Preview Geometry Cache

    Store unrotated geometric primitives for interactive preview.

    The existing GenerateMengerGeometry() function is used for both
    normal rendering and preview generation.

    Geometry is generated only when explicitly requested.
**************************************************************************/

static const size_t MAX_MENGER_PREVIEW_PRIMITIVES = 100000;

/**************************************************************************
    ClearMengerPreviewGeometry()

    Release the preview cache.
**************************************************************************/

void ClearMengerPreviewGeometry()
    {
    std::vector<MengerPreviewPrimitive>().swap(MengerPreviewGeometry);
    }

/**************************************************************************
    BuildMengerPreviewGeometry()

    Generate the current Menger subtype using the shared dispatcher.

    No drawing occurs. Primitives are stored in unrotated object space.

    Returns the primitive count, or -1 on failure.
**************************************************************************/

int BuildMengerPreviewGeometry(int depth)
    {
    ClearMengerPreviewGeometry();

    if (depth < 0 || depth > 8)
	return -1;

    size_t CubeCount = 0;
    size_t SphereCount = 0;

    /**********************************************************************
	Cache a cube-style callback record.

	Translate the original polyhedral subtypes into their
	corresponding preview object types.

	Generalised constructions retain their supplied ObjectType.
    **********************************************************************/

    auto CacheCube = [&](const MengerCube& Cube) -> bool
	{
	if (MengerPreviewGeometry.size() >= MAX_MENGER_PREVIEW_PRIMITIVES)
	    return false;

	int ObjectType = Cube.ObjectType;

	switch (gManp->subtype)
	    {
	    case 4: ObjectType = 7; break;    // Square-based pyramid
	    case 5: ObjectType = 3; break;    // Tetrahedron
	    case 6: ObjectType = 4; break;    // Octahedron
	    case 7: ObjectType = 5; break;    // Icosahedron
	    case 8: ObjectType = 6; break;    // Dodecahedron
	    case 9: ObjectType = 8; break;    // Triangular prism
	    }

	MengerPreviewPrimitive Primitive =
	    {
	    MENGER_PREVIEW_CUBE,
	    Cube.x, Cube.y, Cube.z,
	    Cube.size,
	    Cube.ConstructionStage,
	    ObjectType,
	    Cube.RotationAxis,
	    Cube.RotationAngle,
	    Cube.RodWidth,
	    Cube.RodDX,
	    Cube.RodDY,
	    Cube.RodDZ
	    };

	MengerPreviewGeometry.push_back(Primitive);
	CubeCount++;

	return true;
	};

    /**********************************************************************
	Cache a sphere, retaining its actual radius.
    **********************************************************************/

    auto CacheSphere = [&](double x, double y, double z, double radius, int ConstructionStage = -1) -> bool
	{
	if (MengerPreviewGeometry.size() >= MAX_MENGER_PREVIEW_PRIMITIVES)
	    return false;

	MengerPreviewPrimitive Primitive =
	    {
	    MENGER_PREVIEW_SPHERE,
	    x, y, z,
	    radius,
	    ConstructionStage,
	    2
	    };

	MengerPreviewGeometry.push_back(Primitive);
	SphereCount++;

	return true;
	};

    /**********************************************************************
	ONE shared subtype dispatcher.

	No preview-specific subtype switch is required.
    **********************************************************************/

    const bool Success = GenerateMengerGeometry(
	gManp->subtype, depth, CacheCube, CacheSphere);

    if (!Success)
	{
	OutputDebugStringA("Menger Preview: Geometry generation failed or limit reached\n");
	ClearMengerPreviewGeometry();
	return -1;
	}

#ifdef _DEBUG
    char Buffer[256];

    _snprintf_s(Buffer, sizeof(Buffer), _TRUNCATE,
	"Menger Preview: Subtype=%d Depth=%d Cubes=%zu Spheres=%zu Total=%zu Memory=%zu bytes\n",
	gManp->subtype, depth, CubeCount, SphereCount,
	MengerPreviewGeometry.size(),
	MengerPreviewGeometry.capacity() * sizeof(MengerPreviewPrimitive));

    OutputDebugStringA(Buffer);
#endif

    return (int)MengerPreviewGeometry.size();
    }

/**************************************************************************
    DrawMengerPreviewGeometry()

    Draw cached cubes, tetrahedra and spheres into the same preview DIB
    and Z-buffer, with shared rotation, automatic scaling and lighting.
**************************************************************************/

void DrawMengerPreviewGeometry(CPreview& Preview, const double Rotation[3], const double Lighting[6], double Perspective)
    {
    if (MengerPreviewGeometry.empty())
        {
        DrawMengerPreviewCube(Preview, Rotation, Lighting, Perspective);
        return;
        }

    std::vector<MengerCube> Cubes;
    std::vector<MengerPreviewPrimitive> Spheres;
    Cubes.reserve(MengerPreviewGeometry.size());
    Spheres.reserve(MengerPreviewGeometry.size());

    for (size_t i = 0; i < MengerPreviewGeometry.size(); i++)
        {
        const MengerPreviewPrimitive& Primitive = MengerPreviewGeometry[i];

        if (Primitive.Type == MENGER_PREVIEW_SPHERE)
            {
            Spheres.push_back(Primitive);
            }
        else if (gManp->subtype == 15 || gManp->subtype == 16 || gManp->subtype == 17)
            {
            /**************************************************************
                These subtypes pass sphere primitives via the cube callback.
                Match the radius used by RunMengerSponge().
            **************************************************************/

            MengerPreviewPrimitive Sphere = Primitive;
            Sphere.Type = MENGER_PREVIEW_SPHERE;
            Sphere.size = Primitive.size * sqrt(6.0) / 12.0;
            Sphere.ObjectType = 2;
            Spheres.push_back(Sphere);
            }
        else
            {
	    const MengerCube Cube =
		{
		Primitive.x,
		Primitive.y,
		Primitive.z,
		Primitive.size,
		Primitive.ConstructionStage,
		Primitive.ObjectType,
		Primitive.RotationAxis,
		Primitive.RotationAngle,
		Primitive.RodWidth,
		Primitive.RodDX,
		Primitive.RodDY,
		Primitive.RodDZ
		};

            Cubes.push_back(Cube);
            }
        }

    DrawMengerPreviewCubes(
	Preview,
	Rotation,
	Lighting,
	Perspective,
	Cubes.empty() ? NULL : Cubes.data(),
	Cubes.size(),
	Spheres.empty() ? NULL : Spheres.data(),
	Spheres.size());
    }

/**************************************************************************
    RunMengerSponge()

    Generate and render a 3D Menger sponge.

    Parameters:
    param[0] = Recursion depth
    param[1] onwards = Subtype-specific colours and parameters

    Rotation, lighting and perspective are stored in View3D.

    Render each cube immediately as it is generated.

    Use wpixels as a Z-buffer for hidden-surface removal.

    No cube vector or sorting is required.
**************************************************************************/

int COtherFunctions::RunMengerSponge()
    {
    int depth = (int)gManp->param[0];

    if (depth < 0)
        depth = 0;

    if (depth > 8)
        depth = 8;

    if (mandel_width <= 0.0 || ScreenRatio <= 0.0)
        return -1;

    /**************************************************************************
	Calculate the expected cube count for the selected subtype.

	This is used for progress reporting.
    **************************************************************************/

    const int subtype = gManp->subtype;
    const int children = MengerSpecific[subtype].children;

    const char *primitiveName =
	(subtype == 14) ? "boxes" :
		(subtype == 15 || subtype == 16 || subtype == 17 || subtype == 19) ? "spheres" :
			(subtype == 18 || subtype == 20 || subtype == 24 || subtype == 25 || subtype == 26) ? "primitives" : "cubes";

    size_t count = 1;

    switch (subtype)
	{
	case 26:
	    {
	    const char *Error = ValidateCurvedSpiralParams();

	    if (Error != nullptr)
		{
		MessageBox(hwnd, Error, "ManpWIN", MB_OK | MB_ICONEXCLAMATION);
		return -1;
		}

	    const int Steps = depth * 8 + 1;

	    count = 24 * Steps;
	    count += 24 * (Steps - GetCurvedSpiralRodStep(Steps));
	    break;
	    }

	case 25:
	    {
	    const char *Error = ValidateRotatedRecursiveParams();

	    if (Error != nullptr)
		{
		MessageBox(hwnd, Error, "ManpWIN", MB_OK | MB_ICONEXCLAMATION);
		return -1;
		}

	    count = 6 * (int)gManp->param[7] * (depth * 8 + 1);
	    break;
	    }

	case 24:
	    {
	    const GenericMengerParams Params = LoadGenericMengerParams(depth);

	    const char *Error = ValidateGenericMengerParams(Params);

	    if (Error != nullptr)
		{
		MessageBox(hwnd, Error, "ManpWIN", MB_OK | MB_ICONEXCLAMATION);
		return -1;
		}

	    if (Params.CentralObjectType > 8 || Params.ChildObjectType > 8)
		{
		MessageBox(hwnd, "Only cube, sphere and tetrahedron constructions are currently supported.", "ManpWIN", MB_OK | MB_ICONEXCLAMATION);
		return -1;
		}

	    if (!CountGenericMengerPrimitives(Params, count))
		{
		MessageBox(hwnd, "Unable to calculate the number of construction primitives.", "ManpWIN", MB_OK | MB_ICONEXCLAMATION);
		return -1;
		}

	    if (count > 10000000)
		{
		MessageBox(hwnd, "Construction exceeds 10 million primitives. Reduce recursion depth.", "ManpWIN", MB_OK | MB_ICONEXCLAMATION);
		return -1;
		}

	    break;
	    }

	case 23:
	    {
	    const int stage = (depth > 7) ? 7 : depth;

	    count = 1;

	    for (int i = 0; i < stage; i++)
		count *= 7;

	    break;
	    }


	/**********************************************************************
	    Subtype 21 - Hierarchical Cubic Construction.

	    Each construction stage contains seven copies or
	    primitives:

		1 central object
		6 surrounding recursive copies

	    The total number of cubes is therefore:

		count(0) = 1
		count(n) = 1 + 6*count(n-1), stages 1-2
		count(3) = 6*count(2)
		count(n) = 7*count(n-1),   stages 4-6
	**********************************************************************/

	case 22:
	    {
	    const int stage = (depth > 6) ? 6 : depth;
	    count = 1;

	    for (int i = 1; i <= stage; i++)
		{
		if (i == 1)
		    count = 1 + 6 * count;
		else if (i == 2)
		    count *= 6;
		else if (i == 3)
		    count = 6 * (count - 1);
		else
		    count *= 7;
		}
	    break;
	    }

	case 21:
	    {
	    const int stage = (depth > 6) ? 6 : depth;

	    count = 1;

	    for (int i = 1; i <= stage; i++)
		{
		if (i <= 2)
		    count = 1 + 6 * count;
		else if (i == 3)
		    count *= 6;
		else
		    count *= 7;
		}
	    break;
	    }

	/**********************************************************************
	    Subtype 20 - Original Bourke sphere/cube construction.

	    Stage 0:
		One cube.

	    Stages 1-3:
		One sphere plus six previous-stage constructions.

	    Stages 4-6:
		Seven previous-stage constructions.

	    Count actual rendering callback invocations.
	**********************************************************************/

	case 20:
	    {
	    const int stage = (depth > 6) ? 6 : depth;

	    count = 1;

	    for (int i = 1; i <= stage; i++)
		{
		if (i <= 3)
		    count = 1 + 6 * count;
		else
		    count *= 7;
		}

	    break;
	    }

	case 19:
	    {
	    count = 1;

	    for (int i = 1; i <= depth; i++)
		count = 1 + 4 * count;

	    break;
	    }

	case 18:    // Bourke mixed sphere/cube construction
	    {
	    const int stage = (depth > 6) ? 6 : depth;

	    count = 1;

	    for (int i = 1; i <= stage; i++)
		{
		if (i == 1)
		    count = 1 + 6 * count;
		else if (i == 2)
		    count *= 6;
		else if (i == 3)
		    count = 1 + 6 * count;
		else
		    count *= 7;
		}

	    break;
	    }

	case 17:    // Tetrahedral sphere tree with edge spheres
	    {
	    count = 0;
	    size_t generation = 1;

	    for (int i = 0; i <= depth; i++)
		{
		// Each recursive node draws seven spheres.
		count += 7 * generation;

		// Four tetrahedral children per node.
		generation *= 4;
		}

	    break;
	    }

	case 16:		// Experimental orthogonal sphere growth
	    {
	    count = 1;
	    size_t generation = 1;

	    for (int i = 0; i < depth; i++)
		{
		generation *= 6;
		count += generation;
		}
	    break;
	    }

	case 15:		// Spherical Tetrahedron
	    {
	    count = 1;
	    size_t generation = 1;

	    for (int i = 0; i < depth; i++)
		{
		generation *= 4;
		count += generation;
		}
	    break;
	    }
	case 14:	    // Galena - recursive cubic primitive
	    {
	    count = 1;
	    size_t generation = 1;

	    for (int i = 0; i < depth; i++)
		{
		generation *= 6;
		count += generation;
		}
	    break;
	    }

	case 13:	    // Additive cubic crystal
	    {
	    size_t generation = 6;

	    for (int i = 0; i < depth; i++, generation *= 5)
		count += generation;
	    break;
	    }

	default:	    // Standard recursive subdivision
	    for (int i = 0; i < depth; i++)
		count *= children;
	    break;
	}

    /**********************************************************************
        Initialise the existing ManpWIN plotting interface.
    **********************************************************************/

    Plot.InitPlot(gManp->threshold, TrueCol, &gManp->wpixels, gManp->xdots, gManp->ydots, gManp->xdots, gManp->ydots, Dib->BitsPerPixel, Dib, USEPALETTE);

    /**********************************************************************
        Initialise wpixels as a Z-buffer.
    **********************************************************************/

    std::fill(gManp->wpixels.begin(), gManp->wpixels.end(), -(std::numeric_limits<float>::infinity)());

    /**********************************************************************
        Initialise the rotation matrix once.
    **********************************************************************/

    CMatrix Mat;

    Mat.InitTransformation(0.0, 0.0, 0.0, gManp->View3D.Rotation[0], gManp->View3D.Rotation[1], gManp->View3D.Rotation[2]);

    /**********************************************************************
	Calculate lighting directions and intensities once per render.

	All polygon faces and spheres share these settings.
	No trigonometric calculations are needed during rendering.
    **********************************************************************/

    CurrentMengerLighting = GetMengerLighting(gManp->View3D.Lighting);

    /**********************************************************************
        Set the camera for the full image; at zero the original
        orthographic projection is used without modification.
    **********************************************************************/

    CurrentMengerCameraDistance = MengerCameraDistance(mandel_width, gManp->View3D.Perspective);
    CurrentMengerCameraX = hor + mandel_width * ScreenRatio * 0.5;
    CurrentMengerCameraY = vert + mandel_width * 0.5;

    /**********************************************************************
        Initialise progress reporting.
    **********************************************************************/

    size_t rendered = 0;
    int lastPercent = -1;

    /**********************************************************************
        Render callback.

        Shared by the cube and rectangular box render callbacks.

        Return false to interrupt the calculation.
    **********************************************************************/

    auto CheckProgress = [&]() -> bool
        {
	if (subtype == 13 || subtype == 24 || subtype == 25 || subtype == 26 || (rendered & 255) == 0)
	    {
            int percent = (int)(100.0 * (double)rendered / (double)count);

            if (percent != lastPercent)
                {
                lastPercent = percent;
		_snprintf_s(gManp->MengerStatus, sizeof(gManp->MengerStatus), _TRUNCATE, "Menger Sponge: Rendering %d%% (%zu / %zu %s)", percent, rendered, count, primitiveName);
		}

            if (user_data(hwnd) == -1)
                return false;
            }

        return true;
        };

    auto RenderCube = [&](const MengerCube& cube) -> bool
	{
	if (!CheckProgress())
	    return false;

	switch (subtype)
	    {
	    case 4:
		DrawMengerPyramid(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio);
		break;

	    case 5:
		DrawMengerTetrahedron(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio);
		break;

	    case 6:     // Sierpinski Octahedron
	    case 7:     // Sierpinski Icosahedron
	    case 8:     // Sierpinski Dodecahedron
		DrawMengerPolyhedron(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio, *GetMengerPolyhedron(subtype));
		break;

	    case 9:     // Crossed Menger - Triangular Prism
		DrawMengerTriangularPrism(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio);
		break;

	    case 15:    // Spherical Tetrahedron
	    case 16:    // Spherical Octahedral Sponge
	    case 17:    // Tetrahedral Octahedral Sphere Sponge
		DrawMengerSphere(Plot, Dib, gManp->xdots, gManp->ydots, cube.x, cube.y, cube.z, cube.size * sqrt(6.0) / 12.0, Mat, hor, vert, mandel_width, ScreenRatio, cube.ConstructionStage);
		break;

	    case 24:    // Generalised recursive construction
	    case 25:    // Recursive rotations
	    case 26:    // Curved spiral construction
			// Select the actual primitive rather than the fractal subtype.
		{
		const MengerPolyhedron *poly = GetMengerObjectPolyhedron(cube.ObjectType);

		if (poly)
		    DrawMengerPolyhedron(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio, *poly);
		else if (cube.ObjectType == 3)
		    DrawMengerTetrahedron(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio);
		else if (cube.ObjectType == 7)
		    DrawMengerPyramid(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio);
		else if (cube.ObjectType == 8)
		    DrawMengerTriangularPrism(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio);
		else
		    DrawMengerCube(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio);
		break;
		}

	    default:
		DrawMengerCube(Plot, Dib, gManp->xdots, gManp->ydots, cube, Mat, hor, vert, mandel_width, ScreenRatio);
		break;
	    }

	rendered++;

	return true;
	};

    /**********************************************************************
	Sphere rendering callback for subtype 18.

	Uses the existing sphere renderer and shared Z-buffer.
    **********************************************************************/

    auto RenderSphere = [&](double x, double y, double z, double radius, int ConstructionStage = -1) -> bool
	{
	if (!CheckProgress())
	    return false;

	DrawMengerSphere(Plot, Dib, gManp->xdots, gManp->ydots, x, y, z, radius, Mat, hor, vert, mandel_width, ScreenRatio, ConstructionStage);
	rendered++;

	return true;
	};

    /**********************************************************************
        Generate and render the Menger sponge.

        Each terminal cube is drawn immediately and discarded.
    **********************************************************************/

    if (!GenerateMengerGeometry(subtype, depth, RenderCube, RenderSphere))
	return -1;

    /**********************************************************************
        Rendering completed successfully.
    **********************************************************************/

    _snprintf_s(gManp->MengerStatus, sizeof(gManp->MengerStatus), _TRUNCATE, "Menger Sponge: Complete (%zu %s)", rendered, primitiveName);

#ifdef _DEBUG
    OutputDebugStringA(gManp->MengerStatus);
    OutputDebugStringA("\n");
#endif

    return 0;
    }

/**************************************************************************
    setup_Menger()

    Count the available Menger formulae in MengerSpecific[].
    The final database entry must have a NULL name.
**************************************************************************/

static int MengerPtr = 0;
static int MengerNum = 0;

int setup_Menger(void)
    {
    if (!MengerNum)
	{
	while (MengerSpecific[MengerNum].name)
	    MengerNum++;
	}
    return 0;
    }

/**************************************************************************
    LoadMengerParams()

    Load the default mathematical parameters, 3D viewing configuration
    and starting view for the selected Menger formula.
**************************************************************************/

void LoadMengerParams(void)
    {
    const int subtype = gManp->subtype;

    // Load the subtype-specific parameters.
    for (int i = 0; i < NUMPARAM; i++)
	gManp->param[i] = MengerSpecific[subtype].paramvalue[i];

    // Load the default 3D transformation and lighting parameters.
    gManp->View3D = MengerSpecific[subtype].View3D;
    gManp->Using3DandLighting = false;

    // Restore the initial viewing window.
    gManp->hor = MengerSpecific[subtype].xmin;
    gManp->vert = MengerSpecific[subtype].ymin;
    gManp->mandel_width = MengerSpecific[subtype].width;
    }

/**************************************************************************
    SelectMengerDlg()

    Display the available Menger fractal subtypes and update
    the subtype from the selected database entry.

    The subtype is determined by its position in MengerSpecific[].
**************************************************************************/

INT_PTR CALLBACK SelectMengerDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
    static int index;

    switch (message)
	{
	case WM_INITDIALOG:
	    {
	    SetDlgItemText(hDlg, ID_LISTTITLE, "Menger Sponges");

	    for (int i = 0; i < MengerNum; i++)
		{
		SendDlgItemMessage(hDlg, IDM_LSYSTEM, LB_ADDSTRING, 0, (LPARAM)(LPSTR)MengerSpecific[i].name);
		}

	    SendDlgItemMessage(hDlg, IDM_LSYSTEM, LB_SETCURSEL, (WPARAM)MengerPtr, 0L);
	    return TRUE;
	    }

	case WM_COMMAND:
	    {
	    switch (LOWORD(wParam))
		{
		case IDOK:
		    {
		    index = (int)SendDlgItemMessage(hDlg, IDM_LSYSTEM, LB_GETCURSEL, 0, 0L);

		    if (index == LB_ERR)
			{
			MessageBox(hDlg, "No Choice selected", "Select From a List", MB_OK | MB_ICONEXCLAMATION);
			return TRUE;
			}

		    MengerPtr = index;
		    gManp->subtype = MengerPtr;

		    EndDialog(hDlg, TRUE);
		    return TRUE;
		    }

		case IDCANCEL:
		    {
		    EndDialog(hDlg, FALSE);
		    return TRUE;
		    }

		case IDM_LSYSTEM:
		    {
		    if (HIWORD(wParam) == LBN_DBLCLK)
			{
			index = (int)SendDlgItemMessage(hDlg, IDM_LSYSTEM, LB_GETCURSEL, 0, 0L);

			if (index == LB_ERR)
			    {
			    MessageBox(hDlg, "No Choice selected", "Select From a List", MB_OK | MB_ICONEXCLAMATION);
			    return TRUE;
			    }

			MengerPtr = index;
			gManp->subtype = MengerPtr;

			EndDialog(hDlg, TRUE);
			return TRUE;
			}

		    return TRUE;
		    }
		}
	    break;
	    }
	}

    return FALSE;
    }
