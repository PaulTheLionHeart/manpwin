/*
    MengerGeometry.h

    Shared polyhedral geometry for recursive constructions,
    child arrangements, rendering and interactive previews.
    
    
    Written in Microsoft Visual C++ by Paul de Leeuw.
*/

#pragma once

#include <cmath>

/**************************************************************************
    Geometric data for recursive polyhedral fractals
**************************************************************************/

struct MengerPolyhedron
    {
    const double(*vertices)[3];
    const int(*faces)[5];
    int vertexCount, faceCount, verticesPerFace, colourCount;
    double scale;
    };

static const double octaVertices[6][3] =
    {
    {0.5, 0.0, 0.0}, {-0.5, 0.0, 0.0},
    {0.0, 0.5, 0.0}, {0.0, -0.5, 0.0},
    {0.0, 0.0, 0.5}, {0.0, 0.0, -0.5}
    };

static const int octaFaces[8][5] =
    {
    {0, 2, 4}, {0, 4, 3}, {0, 3, 5}, {0, 5, 2},
    {1, 5, 3}, {1, 2, 5}, {1, 4, 2}, {1, 3, 4}
    };

static const MengerPolyhedron Octahedron =
    {
    octaVertices, octaFaces, 6, 8, 3, 4, 0.5
    };

/**************************************************************************
    Icosahedron and Dodecahedron geometry
**************************************************************************/

static const double PolyA = 0.5;
static const double PolyB = 0.3090169943749474;
static const double PolyC = 0.1909830056250526;

static const double icosaVertices[12][3] =
    {
    {0,-PolyB,-PolyA}, {0,-PolyB,PolyA}, {0,PolyB,-PolyA}, {0,PolyB,PolyA},
    {-PolyA,0,-PolyB}, {PolyA,0,-PolyB}, {-PolyA,0,PolyB}, {PolyA,0,PolyB},
    {-PolyB,-PolyA,0}, {-PolyB,PolyA,0}, {PolyB,-PolyA,0}, {PolyB,PolyA,0}
    };

static const int icosaFaces[20][5] =
    {
    {4,0,8}, {3,1,7}, {8,1,6}, {6,4,8}, {6,1,3},
    {6,3,9}, {9,4,6}, {5,0,2}, {9,2,4}, {2,0,4},
    {10,1,8}, {10,0,5}, {8,0,10}, {7,1,10}, {10,5,7},
    {9,3,11}, {11,3,7}, {7,5,11}, {11,2,9}, {5,2,11}
    };

static const MengerPolyhedron Icosahedron =
    {
    icosaVertices, icosaFaces, 12, 20, 3, 4, 0.3819660112501052
    };

static const double dodecaVertices[20][3] =
    {
    {-PolyB,-PolyB,-PolyB}, {-PolyB,-PolyB,PolyB}, {-PolyB,PolyB,-PolyB}, {-PolyB,PolyB,PolyB},
    {PolyB,-PolyB,-PolyB}, {PolyB,-PolyB,PolyB}, {PolyB,PolyB,-PolyB}, {PolyB,PolyB,PolyB},
    {0,-PolyC,-PolyA}, {0,-PolyC,PolyA}, {0,PolyC,-PolyA}, {0,PolyC,PolyA},
    {-PolyA,0,-PolyC}, {PolyA,0,-PolyC}, {-PolyA,0,PolyC}, {PolyA,0,PolyC},
    {-PolyC,-PolyA,0}, {-PolyC,PolyA,0}, {PolyC,-PolyA,0}, {PolyC,PolyA,0}
    };

static const int dodecaFaces[12][5] =
    {
    {5,9,1,16,18}, {14,12,0,16,1}, {18,16,0,8,4},
    {6,13,4,8,10}, {10,8,0,12,2}, {3,17,2,12,14},
    {5,18,4,13,15}, {6,10,2,17,19}, {15,13,6,19,7},
    {3,14,1,9,11}, {11,9,5,15,7}, {19,17,3,11,7}
    };

static const MengerPolyhedron Dodecahedron =
    {
    dodecaVertices, dodecaFaces, 20, 12, 5, 5, 0.2763932022500210
    };

/**************************************************************************
    Select geometric data for the current polyhedron
**************************************************************************/

static const MengerPolyhedron *GetMengerPolyhedron(int subtype)
    {
    switch (subtype)
	{
	case 6: return &Octahedron;
	case 7: return &Icosahedron;
	case 8: return &Dodecahedron;
	default: return NULL;
	}
    }

/**************************************************************************
    Select polyhedral geometry by generalised construction object type.
    Shared by the main renderer and interactive preview.
**************************************************************************/

static const MengerPolyhedron *GetMengerObjectPolyhedron(int ObjectType)
    {
    switch (ObjectType)
	{
	case 4: return &Octahedron;
	case 5: return &Icosahedron;
	case 6: return &Dodecahedron;
	default: return nullptr;
	}
    }

/**************************************************************************
    Normalised regular tetrahedron.

    Three vertices form an equilateral triangular base.
    The fourth vertex is the apex, pointing along the Y axis.

    All six edges have unit length.
**************************************************************************/

static const double tetraVertices[4][3] =
    {
    { -0.5, -0.408248290463863, -0.288675134594813 },
    {  0.5, -0.408248290463863, -0.288675134594813 },
    {  0.0, -0.408248290463863,  0.577350269189626 },
    {  0.0,  0.408248290463863,  0.0 }
    };

/**************************************************************************
    Outward-facing triangular faces of the regular tetrahedron.

    Shared by the main renderer and interactive preview.
**************************************************************************/

static const int tetraFaces[4][3] =
    {
    { 0, 3, 1 },
    { 1, 3, 2 },
    { 2, 3, 0 },
    { 0, 1, 2 }
    };

/**************************************************************************
    Square-based pyramid geometry.

    Shared by the main renderer and interactive preview.
    Four triangular sides and one square base.
**************************************************************************/

static const double pyramidVertices[5][3] =
    {
    {-0.5, -0.5, -0.5},
    {-0.5, -0.5,  0.5},
    { 0.5, -0.5,  0.5},
    { 0.5, -0.5, -0.5},
    { 0.0,  0.5,  0.0}
    };

static const int pyramidFaces[5][4] =
    {
    {0, 1, 4, -1},
    {1, 2, 4, -1},
    {2, 3, 4, -1},
    {3, 0, 4, -1},
    {0, 3, 2,  1}
    };

static const int pyramidFaceSizes[5] = { 3, 3, 3, 3, 4 };

/**************************************************************************
    Triangular prism geometry.

    Equilateral triangular ends in the XY plane.
    The prism extends along the Z axis.

    Shared by the main renderer and interactive preview.
**************************************************************************/

static const double prismHeight = sqrt(3.0) / 6.0;

static const double prismVertices[6][3] =
    {
    {-0.5, -prismHeight,       -0.5},
    { 0.5, -prismHeight,       -0.5},
    { 0.0,  2.0 * prismHeight, -0.5},

    {-0.5, -prismHeight,        0.5},
    { 0.5, -prismHeight,        0.5},
    { 0.0,  2.0 * prismHeight,  0.5}
    };

static const int prismFaces[5][4] =
    {
    {0, 2, 1, -1},
    {3, 4, 5, -1},
    {0, 1, 4,  3},
    {1, 2, 5,  4},
    {2, 0, 3,  5}
    };

static const int prismFaceSizes[5] = { 3, 3, 4, 4, 4 };

static const int prismColourIndices[5] = { 4, 4, 1, 2, 3 };

