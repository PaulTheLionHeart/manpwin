/*
    QuasiFuchsianFn.cpp - Rendering Quasi-Fuchsian fractals

    Includes Apollonian IFS, Descartes-circle DFS and
    trace-based Kleinian limit-set rendering.

    Original Apollonian material:
	Thanks to Paul Bourke, July 2026.

    Quasi-Fuchsian methods:
	Based in part on Chris King's Quasi-Fuchsian work.

    Written in Microsoft Visual C++ by Paul de Leeuw.
*/

#include <cmath>
#include <vector>
#include <complex>
#include <algorithm>
#include "OtherFunctions.h"
#include "Manp.h"

/**************************************************************************
    RunApollonianIFS()

    Original Quasi-Fuchsian Fractal in ManpWIN
**************************************************************************/

int	COtherFunctions::RunApollonianIFS()
    {
    long    n;
    int	    ix,iy;
    double  x=0.2,y=0.3,x1=0,y1=0,r=SQRT3;
    double  a0, b0, f1x, f1y;
    long    count = 10000000;
    DWORD   colour;

    Plot.InitPlot(gManp->threshold, TrueCol, &gManp->wpixels, gManp->xdots, gManp->ydots, gManp->xdots, gManp->ydots, Dib->BitsPerPixel, Dib, USEPALETTE);
    xscale = (double) (gManp->xdots - 1) / (mandel_width * ScreenRatio);
    yscale = (double) (gManp->ydots - 1) / mandel_width;

    count = (long)gManp->param[0];
    colour = (DWORD)gManp->param[1];
    *totpasses = 10;
    srand((unsigned)time(NULL));			// randomise things

    for (n = 0; n < count; n++) 
	{
	if (UserData(hwnd) == -1)		// user pressed a key?
	    return -1;
	*curpass = n * 10 / count;
	a0 = 3 * (1 + r - x) / (pow(1 + r - x,2.0) + y*y) - (1 + r) / (2+r);
	b0 = 3 * y / (pow(1 + r - x,2.0) + y*y);
	f1x = a0 / (a0*a0 + b0*b0);
	f1y = -b0 / (a0*a0 + b0*b0);

	int transform = rand() % 3;
	switch (transform) 
	    {
	    case 0:
		x1 = 3 * (1 + r - x) / (pow(1 + r - x,2.0) + y*y) - (1 + r) / (2 + r);
		y1 = 3 * y / (pow(1 + r - x,2.0) + y*y);
		break;
	    case 1:
		x1 = -f1x / 2 - f1y * r / 2;
		y1 = f1x * r / 2 - f1y / 2;
		break;
	    case 2:
		x1 = -f1x / 2 + f1y * r / 2;
		y1 = -f1x * r / 2 - f1y / 2;
		break;
	    }

	// Advance the IFS orbit on every iteration.
	x = x1;
	y = y1;

	// Discard the first 100 transient points.
	if (n < 100)
	    continue;

	// Plot the point produced by the selected transformation.
	ix = (int)((x - hor) * xscale);
	iy = (int)((vert + mandel_width - y) * yscale);

	if (ix < 0 || iy < 0 || ix >= gManp->xdots || iy >= gManp->ydots)
	    continue;

	DWORD plotColour = colour;
	if (colour == 0)
	    {
	    // Colour according to the selected IFS transformation.
	    static const DWORD streamColours[3] = { 1, 2, 4 };
	    plotColour = streamColours[transform];
	    }

	Plot.PlotPoint((WORD)ix, (WORD)iy, plotColour);
	}
    return 0;
    }

/**************************************************************************
    RunQuasiFuchsianDFS()

    Subtype 1 - Apollonian Gasket (Depth-First Circle Generation)

    Generate an Apollonian gasket by recursively replacing one circle
    in a Descartes configuration of four mutually tangent circles.

    This is a geometric DFS implementation for the first subtype.
    It is not yet the general trace-based Quasi-Fuchsian algorithm.

    param[0] = Minimum circle radius in pixels
    param[1] = Maximum circles to process
    param[2] = Colour (0 = four-colour split)
    param[3] = Initial circle configuration (1 or 2)

    threshold = Maximum DFS depth

    The initial configuration consists of:
	Outer circle: radius 1
	Upper circle: radius 1/2
	Lower circle: radius 1/2
	Left circle: radius 1/3

    Reflecting the left circle produces the corresponding right circle.
**************************************************************************/

int COtherFunctions::RunQuasiFuchsianDFS()
    {
    struct QFCircle
	{
	double bend;
	double x;
	double y;
	};

    struct QFNode
	{
	QFCircle circle[4];
	int last;
	int depth;
	int stream;
	};

    const double PI2 = 6.2831853071795864769;

    double minRadius = gManp->param[0];
    long maxCircles = (long)gManp->param[1];
    DWORD colour = (DWORD)gManp->param[2];
    int maxDepth = (int)gManp->threshold;

    if (minRadius <= 0.0)
	minRadius = 0.5;

    if (maxCircles < 1)
	maxCircles = 100000;

    if (maxDepth < 1)
	maxDepth = 18;

    if (maxDepth > 100)
	maxDepth = 100;

    if (mandel_width == 0.0 || ScreenRatio == 0.0)
	return -1;

    Plot.InitPlot(gManp->threshold, TrueCol, &gManp->wpixels,
	gManp->xdots, gManp->ydots, gManp->xdots, gManp->ydots,
	Dib->BitsPerPixel, Dib, USEPALETTE);

    xscale = (double)(gManp->xdots - 1) / (mandel_width * ScreenRatio);
    yscale = (double)(gManp->ydots - 1) / mandel_width;

    *totpasses = 10;
    *curpass = 0;

    /**********************************************************************
	Plot one circle using the existing ManpWIN plotting system.
    **********************************************************************/
    auto PlotCircle = [&](const QFCircle& c, DWORD plotColour)
	{
	if (c.bend == 0.0)
	    return;

	double radius = fabs(1.0 / c.bend);

	if (!std::isfinite(radius) || !std::isfinite(c.x) || !std::isfinite(c.y))
	    return;

	// Ignore circles entirely outside the viewing rectangle.
	double left = hor;
	double right = hor + (double)gManp->xdots / xscale;
	double bottom = vert;
	double top = vert + mandel_width;

	if (c.x + radius < left || c.x - radius > right ||
	    c.y + radius < bottom || c.y - radius > top)
	    return;

	double pixelRadius = radius *
	    (fabs(xscale) > fabs(yscale) ? fabs(xscale) : fabs(yscale));

	int steps = (int)(PI2 * pixelRadius * 2.0);

	if (steps < 12)
	    steps = 12;

	if (steps > 200000)
	    steps = 200000;

	for (int j = 0; j < steps; j++)
	    {
	    double angle = PI2 * (double)j / (double)steps;

	    double x = c.x + radius * cos(angle);
	    double y = c.y + radius * sin(angle);

	    double px = (x - hor) * xscale;
	    double py = (vert + mandel_width - y) * yscale;

	    if (px < 0.0 || py < 0.0 ||
		px >= (double)gManp->xdots ||
		py >= (double)gManp->ydots)
		continue;

	    Plot.PlotPoint((WORD)px, (WORD)py, plotColour);
	    }
	};

    /**********************************************************************
	Construct the initial Descartes circle configuration.

	Seed 1:
	    Standard configuration with bends (-1, 2, 2, 3).

	Seed 2:
	    Threefold symmetric configuration with three equal
	    inner circles.

	The seed is selected by param[3].
    **********************************************************************/

    QFNode root = {};
    root.last = -1;
    root.depth = 0;
    root.stream = -1;

    int seedType = (int)gManp->param[3];

    switch (seedType)
	{
	default:
	case 1:
	    // Standard Apollonian gasket
	    // Descartes bends (-1, 2, 2, 3)
	    root.circle[0] = { -1.0, 0.0, 0.0 };
	    root.circle[1] = { 2.0, 0.0, 0.5 };
	    root.circle[2] = { 2.0, 0.0, -0.5 };
	    root.circle[3] = { 3.0, -2.0 / 3.0, 0.0 };
	    break;

	case 2:
	    {
	    // Threefold symmetric Apollonian gasket
	    const double k = 1.0 + 2.0 / sqrt(3.0);
	    const double r = 1.0 / k;
	    const double d = 1.0 - r;

	    root.circle[0] = { -1.0, 0.0, 0.0 };
	    root.circle[1] = { k, 0.0, d };
	    root.circle[2] = { k, -sqrt(3.0) * d / 2.0, -d / 2.0 };
	    root.circle[3] = { k, sqrt(3.0) * d / 2.0, -d / 2.0 };
	    }
	    break;
	}

    // Draw the four starting circles.
    static const DWORD streamColours[4] = { 1, 2, 3, 4 };

    for (int i = 0; i < 4; i++)
	{
	DWORD plotColour = (colour == 0) ? streamColours[i] : colour;
	PlotCircle(root.circle[i], plotColour);
	}

    /**********************************************************************
	Depth-first traversal.

	Descartes reflection:
	    b' = 2 * (b1 + b2 + b3) - b4

	The new centre is found from the complex Descartes relation,
	written here in real coordinates.

	Never immediately reflect the same circle twice.
    **********************************************************************/

    std::vector<QFNode> stack;
    stack.push_back(root);

    long processed = 0;

    while (!stack.empty() && processed < maxCircles)
	{
	QFNode node = stack.back();
	stack.pop_back();

	processed++;

	if ((processed & 1023) == 0)
	    {
	    if (UserData(hwnd) == -1)
		return -1;

	    *curpass = (int)(10.0 * (double)processed / (double)maxCircles);
	    }

	if (node.depth >= maxDepth)
	    continue;

	// Reverse order keeps the DFS traversal predictable.
	for (int k = 3; k >= 0; k--)
	    {
	    if (k == node.last)
		continue;

	    double sumB = 0.0;
	    double sumBX = 0.0;
	    double sumBY = 0.0;

	    for (int i = 0; i < 4; i++)
		{
		if (i == k)
		    continue;

		sumB += node.circle[i].bend;
		sumBX += node.circle[i].bend * node.circle[i].x;
		sumBY += node.circle[i].bend * node.circle[i].y;
		}

	    QFCircle old = node.circle[k];
	    QFCircle next;

	    next.bend = 2.0 * sumB - old.bend;

	    if (next.bend <= 0.0)
		continue;

	    next.x = (2.0 * sumBX - old.bend * old.x) / next.bend;
	    next.y = (2.0 * sumBY - old.bend * old.y) / next.bend;

	    if (!std::isfinite(next.x) || !std::isfinite(next.y))
		continue;

	    double radius = 1.0 / next.bend;

	    double pixelRadius = radius * (fabs(xscale) > fabs(yscale) ? fabs(xscale) : fabs(yscale));

	    // A depth-zero reflection starts a new stream.
	    // All subsequent reflections inherit that stream.
	    int stream = (node.depth == 0) ? k : node.stream;

	    DWORD plotColour = (colour == 0) ? streamColours[stream] : colour;

	    PlotCircle(next, plotColour);
	    // This circle is sufficiently small for the display.
	    if (pixelRadius < minRadius)
		continue;

	    QFNode child = node;
	    child.circle[k] = next;
	    child.last = k;
	    child.depth++;
	    child.stream = stream;

	    stack.push_back(child);
	    }
	}

    *curpass = 10;

    return 0;
    }

/**************************************************************************
    RunKleinianDFS()

    Subtypes 2 onwards - Quasi-Fuchsian Limit Sets (Mobius DFS)

    Uses Grandma's Recipe to construct two Mobius generators with a
    parabolic commutator, followed by depth-first word traversal.

    Parameters:
        param[0] = Real part of trace Ta
        param[1] = Imaginary part of trace Ta
        param[2] = Real part of trace Tb
        param[3] = Imaginary part of trace Tb
        param[4] = Epsilon (complex-plane resolution tolerance)
        param[5] = Colour (0 = four-colour split)
        param[6] = Colour Mode (0-3)
        param[7] = Rendering Method (0 = Standard, 1 = Special Words)

        threshold = Maximum DFS depth

    Supports standard three-point neck-protected sampling and
    Chris King's special-word fixed-point sampling.

    Both methods support generator-based colouring.
**************************************************************************/

int COtherFunctions::RunKleinianDFS()
    {
    typedef std::complex<double> Complex;

    struct Mobius
        {
        Complex a, b, c, d;
        };

    struct DFSNode
        {
        Mobius matrix;
        int last;
        int depth;
        int nextChild;
	// First three generators in the DFS word.
	// 0=a, 1=b, 2=A, 3=B.
	// The final generator is already stored in 'last'.
	int firstGenerators[3];
	};

    const Complex I(0.0, 1.0);

    const Complex ta(gManp->param[0], gManp->param[1]);
    const Complex tb(gManp->param[2], gManp->param[3]);

    double epsilon = gManp->param[4];
    DWORD colour = (DWORD)gManp->param[5];

    // Colour Mode:
    // 0 = Normal colouring (Colour = 0: split, > 0: palette index)
    // 1 = Second generator (overrides Colour)
    // 2 = Third generator  (overrides Colour)
    // 3 = Final generator  (overrides Colour)
    // Invalid values default to 0.
    int colourMode = (int)gManp->param[6];
    if (colourMode < 0 || colourMode > 3)
	colourMode = 0;

    static const DWORD generatorColours[4] = { 1, 2, 3, 4 };

    int maxDepth = (int)gManp->threshold;

    if (epsilon <= 0.0)
        epsilon = 0.001;

    if (maxDepth < 1)
        maxDepth = 1000;

    if (maxDepth > 15000)
        maxDepth = 15000;

    if (mandel_width == 0.0 || ScreenRatio == 0.0)
        return -1;

    /**********************************************************************
        Mobius matrix operations.
    **********************************************************************/

    auto Multiply = [](const Mobius& x, const Mobius& y) -> Mobius
        {
        Mobius r;

        r.a = x.a * y.a + x.b * y.c;
        r.b = x.a * y.b + x.b * y.d;
        r.c = x.c * y.a + x.d * y.c;
        r.d = x.c * y.b + x.d * y.d;

        return r;
        };

    auto Inverse = [](const Mobius& m) -> Mobius
        {
        Complex det = m.a * m.d - m.b * m.c;

        Mobius r;

        r.a = m.d / det;
        r.b = -m.b / det;
        r.c = -m.c / det;
        r.d = m.a / det;

        return r;
        };

    auto Trace = [](const Mobius& m) -> Complex
        {
        return m.a + m.d;
        };

    auto Normalise = [](Mobius& m)
        {
        double scale = max(max(std::abs(m.a), std::abs(m.b)), max(std::abs(m.c), std::abs(m.d)));

        if (scale > 0.0 && std::isfinite(scale))
            {
            m.a /= scale;
            m.b /= scale;
            m.c /= scale;
            m.d /= scale;
            }
        };

    auto IsFinite = [](const Complex& z) -> bool
        {
        return std::isfinite(z.real()) && std::isfinite(z.imag());
        };

    /**********************************************************************
	Grandma's Recipe - Mobius Generator Construction

	Calculate Tab = trace(a*b) from:

	    Tab^2 - Ta*Tb*Tab + Ta^2 + Tb^2 = 0

	The two roots satisfy the parabolic commutator condition.

	The alternative root can produce a different limit-set geometry;
	it is not a rendering optimisation.

	The standard root is used by default to preserve the existing
	ManpWIN presets.

	See Chris King's Quasi-Fuchsian implementation.
    **********************************************************************/

    const bool alternateGrandmaRoot = false;
    Complex discriminant = ta * ta * tb * tb - Complex(4.0, 0.0) * (ta * ta + tb * tb);
    Complex sqrtDiscriminant = std::sqrt(discriminant);
    Complex tab = (ta * tb + (alternateGrandmaRoot ? sqrtDiscriminant : -sqrtDiscriminant)) / 2.0;
    Complex denominator = tb * tab - 2.0 * ta + 2.0 * I * tab;

#ifdef _DEBUG
    OutputDebugStringA(alternateGrandmaRoot ? "Kleinian: ALTERNATE Grandma root\n" : "Kleinian: STANDARD Grandma root\n");
#endif

    if (std::abs(denominator) < 1.0e-14)
        {
        MessageBox(hwnd, "Invalid Mobius parameters (singular normalisation).", "ManpWIN", MB_ICONEXCLAMATION | MB_OK);
        return -1;
        }

    Complex z0 = ((tab - 2.0) * tb) / denominator;

    if (std::abs(z0) < 1.0e-14)
        {
        MessageBox(hwnd, "Invalid Mobius parameters (zero normalisation).", "ManpWIN", MB_ICONEXCLAMATION | MB_OK);
        return -1;
        }

    Mobius ab;
    ab.a = tab / 2.0;
    ab.b = (tab - 2.0) / (2.0 * z0);
    ab.c = (tab + 2.0) * z0 / 2.0;
    ab.d = tab / 2.0;

    Mobius b;
    b.a = (tb - 2.0 * I) / 2.0;
    b.b = tb / 2.0;
    b.c = tb / 2.0;
    b.d = (tb + 2.0 * I) / 2.0;

    Mobius B = Inverse(b);
    Mobius a = Multiply(ab, B);
    Mobius A = Inverse(a);

    Mobius gen[4] = { a, b, A, B };

    /**********************************************************************
        Verify the generators.

        Expected:
            det(a) = det(b) = 1
            trace(a) = Ta
            trace(b) = Tb
            trace(a*b*A*B) = -2
    **********************************************************************/

    Mobius comm = Multiply(Multiply(Multiply(a, b), A), B);

    Complex detA = a.a * a.d - a.b * a.c;
    Complex detB = b.a * b.d - b.b * b.c;
    Complex commTrace = Trace(comm);

#ifdef _DEBUG
    char debug[512];

    _snprintf_s(debug, sizeof(debug), _TRUNCATE, 
        "Kleinian: Ta=(%.9g, %.9g) Tb=(%.9g, %.9g) "
        "Tab=(%.9g, %.9g)\n",
        ta.real(), ta.imag(), tb.real(), tb.imag(),
        tab.real(), tab.imag());

    OutputDebugStringA(debug);

    _snprintf_s(debug, sizeof(debug), _TRUNCATE,
        "Kleinian: detA=(%.12g, %.12g) detB=(%.12g, %.12g) "
        "commTrace=(%.12g, %.12g)\n",
        detA.real(), detA.imag(),
        detB.real(), detB.imag(),
        commTrace.real(), commTrace.imag());

    OutputDebugStringA(debug);
#endif

    if (std::abs(detA - Complex(1.0, 0.0)) > 1.0e-7 ||
        std::abs(detB - Complex(1.0, 0.0)) > 1.0e-7 ||
        std::abs(Trace(a) - ta) > 1.0e-7 ||
        std::abs(Trace(b) - tb) > 1.0e-7 ||
        std::abs(commTrace + Complex(2.0, 0.0)) > 1.0e-7)
        {
        MessageBox(hwnd, "Kleinian generator validation failed.", "ManpWIN", MB_ICONEXCLAMATION | MB_OK);
        return -1;
        }

    /**********************************************************************
        Apply a Mobius transformation to a complex point.
    **********************************************************************/

    auto Transform = [&](const Mobius& m, Complex z, Complex& result) -> bool
        {
        Complex den = m.c * z + m.d;

        if (std::abs(den) < 1.0e-14)
            return false;

        result = (m.a * z + m.b) / den;

        return IsFinite(result);
        };

    /**********************************************************************
        Find an attracting fixed point.

        Eigenvalues are the roots of:
            lambda^2 - trace(M)*lambda + det(M) = 0

        The eigenvalue of larger modulus gives the attracting
        projective fixed point for forward iteration.
    **********************************************************************/

    auto FixedPoint = [&](const Mobius& m, Complex& point) -> bool
        {
        Complex tr = Trace(m);
        Complex det = m.a * m.d - m.b * m.c;

        Complex discr = std::sqrt(tr * tr - 4.0 * det);

        Complex lambda1 = (tr + discr) / 2.0;
        Complex lambda2 = (tr - discr) / 2.0;

        Complex lambda = (std::abs(lambda1) >= std::abs(lambda2)) ? lambda1 : lambda2;

        if (std::abs(m.c) > 1.0e-14)
            point = (lambda - m.d) / m.c;
        else if (std::abs(lambda - m.a) > 1.0e-14)
            point = m.b / (lambda - m.a);
        else
            return false;

        return IsFinite(point);
        };

    /**********************************************************************
        Calculate fixed points of the four commutator arrangements.

        The three points per generator correspond to the forward
        commutator, generator tip, and reverse commutator.

        These are used to decide when a DFS branch is sufficiently
        small to plot.
    **********************************************************************/

    Complex fix[3][4];

    const int forward[4][4] =
        {
        { 1, 2, 3, 0 },
        { 2, 3, 0, 1 },
        { 3, 0, 1, 2 },
        { 0, 1, 2, 3 }
        };

    const int reverse[4][4] =
        {
        { 3, 2, 1, 0 },
        { 0, 3, 2, 1 },
        { 1, 0, 3, 2 },
        { 2, 1, 0, 3 }
        };

    for (int k = 0; k < 4; k++)
        {
        Mobius f = gen[forward[k][0]];
        Mobius r = gen[reverse[k][0]];

        for (int j = 1; j < 4; j++)
            {
            f = Multiply(f, gen[forward[k][j]]);
            r = Multiply(r, gen[reverse[k][j]]);
            }

        if (!FixedPoint(f, fix[0][k]) ||
            !FixedPoint(gen[k], fix[1][k]) ||
            !FixedPoint(r, fix[2][k]))
            {
            MessageBox(hwnd, "Unable to calculate Kleinian fixed points.", "ManpWIN",  MB_ICONEXCLAMATION | MB_OK);
            return -1;
            }
        }

    /**********************************************************************
	Chris King's Special Words

	Each word is a product of the four Mobius generators:

	    a, b, A = a^-1, B = b^-1

	The attracting fixed point of each word is used to test the
	geometric size of a DFS branch.

	Streams a and A use four points.
	Streams b and B use three points.

	This is the specialwords1() construction from depthfirst.m.

	param[8] selects the fixed-point sampling method:
	    0 = Standard three-point method with neck protection
	    1 = Special-word method

	Both methods use the same Mobius DFS traversal.    
    **********************************************************************/

    const bool useSpecialWords = (gManp->param[7] != 0.0);

    const char specialWords[4][4][5] =
	{
	{ "bABa", "aBa",  "Baa", "BAba" },
	{ "ABab", "AAb",  "aBAb", ""     },
	{ "BabA", "AbA",  "bAA", "baBA" },
	{ "abAB", "aaB",  "AbaB", ""     }
	};

    const int specialCount[4] = { 4, 3, 4, 3 };

    Complex specialFix[4][4] = {};

    if (useSpecialWords)
	{
	for (int stream = 0; stream < 4; stream++)
	    {
	    for (int n = 0; n < specialCount[stream]; n++)
		{
		// Start with the identity Mobius transformation.
		Mobius wordMatrix = {};

		wordMatrix.a = Complex(1.0, 0.0);
		wordMatrix.d = Complex(1.0, 0.0);

		const char *word = specialWords[stream][n];

		for (int j = 0; word[j] != '\0'; j++)
		    {
		    int generator = -1;

		    switch (word[j])
			{
			case 'a':
			    generator = 0;
			    break;

			case 'b':
			    generator = 1;
			    break;

			case 'A':
			    generator = 2;
			    break;

			case 'B':
			    generator = 3;
			    break;
			}

		    if (generator < 0)
			{
			MessageBox(hwnd,
			    "Invalid Kleinian special word.",
			    "ManpWIN",
			    MB_ICONEXCLAMATION | MB_OK);
			return -1;
			}

		    wordMatrix = Multiply(wordMatrix, gen[generator]);
		    }

		Normalise(wordMatrix);

		if (!FixedPoint(wordMatrix, specialFix[n][stream]))
		    {
		    MessageBox(hwnd,
			"Unable to calculate a special-word fixed point.",
			"ManpWIN",
			MB_ICONEXCLAMATION | MB_OK);
		    return -1;
		    }
		}
	    }

#ifdef _DEBUG
	OutputDebugStringA("Kleinian: special-word fixed points initialised.\n");
#endif
	}


    /**********************************************************************
        Initialise ManpWIN plotting.
    **********************************************************************/

    Plot.InitPlot(gManp->threshold, TrueCol, &gManp->wpixels, gManp->xdots, gManp->ydots, gManp->xdots, gManp->ydots, Dib->BitsPerPixel, Dib, USEPALETTE);

    xscale = (double)(gManp->xdots - 1) / (mandel_width * ScreenRatio);
    yscale = (double)(gManp->ydots - 1) / mandel_width;
    
    // Four DFS root generator streams.
    *totpasses = 4;
    *curpass = 1;

#ifdef _DEBUG
    double minPlotX = 1.0e300;
    double maxPlotX = -1.0e300;
    double minPlotY = 1.0e300;
    double maxPlotY = -1.0e300;
    BOOL haveBounds = FALSE;
#endif

    auto PlotComplexPoint = [&](const Complex& z, DWORD plotColour)
	{
	if (!IsFinite(z))
	    return;

#ifdef _DEBUG
	if (!haveBounds)
	    {
	    minPlotX = maxPlotX = z.real();
	    minPlotY = maxPlotY = z.imag();
	    haveBounds = TRUE;
	    }
	else
	    {
	    if (z.real() < minPlotX)
		minPlotX = z.real();
	    if (z.real() > maxPlotX)
		maxPlotX = z.real();
	    if (z.imag() < minPlotY)
		minPlotY = z.imag();
	    if (z.imag() > maxPlotY)
		maxPlotY = z.imag();
	    }
#endif

	double px = (z.real() - hor) * xscale;
	double py = (vert + mandel_width - z.imag()) * yscale;

	if (px < 0.0 || py < 0.0 ||
	    px >= (double)gManp->xdots ||
	    py >= (double)gManp->ydots)
	    return;

	Plot.PlotPoint((WORD)px, (WORD)py, plotColour);
	};

    auto PlotComplexLine = [&](const Complex& z1, const Complex& z2, DWORD plotColour)
        {
        if (!IsFinite(z1) || !IsFinite(z2))
            return;

        double dx = std::abs(z2.real() - z1.real()) * fabs(xscale);
        double dy = std::abs(z2.imag() - z1.imag()) * fabs(yscale);

        int steps = (int)std::ceil(max(dx, dy));

        if (steps < 1)
            steps = 1;

        if (steps > 4096)
            steps = 4096;

        for (int j = 0; j <= steps; j++)
            {
            double t = (double)j / (double)steps;
            PlotComplexPoint(z1 + t * (z2 - z1), plotColour);
            }
        };

    /**********************************************************************
       Depth-first traversal of words in a, b, A, B.

       Do not immediately follow a generator by its inverse.

       At each node, transform the sample fixed points selected by
       param[8] and test their consecutive separations against epsilon.

       When sufficiently small, draw the segments and terminate
       that branch.

       At maximum depth, plot sample points without joining
       unresolved gaps.
   **********************************************************************/

   // One reusable DFS stack for all four root generators.
   // The vector grows automatically if additional space is needed.
    std::vector<DFSNode> stack;
    stack.reserve((size_t)maxDepth + 4);

    // Use 64-bit counters for potentially very large DFS traversals.
    unsigned long long processed = 0;
    unsigned long long completed = 0;
    unsigned long long plotted = 0;
    unsigned long long epsilonStops = 0;
    unsigned long long depthStops = 0;

    for (int rootIndex = 0; rootIndex < 4; rootIndex++)
        {
	// Reuse the DFS stack for each root.
	stack.clear();

	unsigned long long rootProcessed = 0;
	DFSNode root = {};

	*curpass = rootIndex + 1;
        root.matrix = gen[rootIndex];
        Normalise(root.matrix);
        root.last = rootIndex;
        root.depth = 1;
        root.nextChild = 0;

	root.firstGenerators[0] = rootIndex;
	root.firstGenerators[1] = -1;
	root.firstGenerators[2] = -1;

        stack.push_back(root);

        while (!stack.empty())
            {
            DFSNode& node = stack.back();

	    DWORD plotColour = colour;

	    if (colourMode != 0)
		{
		// Generator colouring modes 1-3 override the Colour parameter.
		int generator = node.firstGenerators[0];

		switch (colourMode)
		    {
		    case 1:
			generator = (node.depth > 1) ? node.firstGenerators[1] : node.last;
			break;

		    case 2:
			generator = (node.depth > 2) ? node.firstGenerators[2] : node.last;
			break;

		    case 3:
			generator = node.last;
			break;
		    }

		plotColour = generatorColours[generator];
		}
	    else if (colour == 0)
		{
		// Original four-colour root streams.
		plotColour = generatorColours[node.firstGenerators[0]];
		}

            if (node.nextChild == 0)
                {
                processed++;
		rootProcessed++;
                if ((processed & 2047) == 0)
                    {
		    _snprintf_s(gManp->QuasiFuchsianStatus, MAXLINE, _TRUNCATE, "Root=%d/4, Nodes=%llu, Depth=%d, Stack=%zu", rootIndex + 1, processed, node.depth, stack.size());
                    if (UserData(hwnd) == -1)
                        return -1;
                    }

		/******************************************************
		    Test the transformed fixed points.

		    Standard method:
			Three points, including the whorl tip.
			Both consecutive distances must be below
			epsilon (neck protection).

		    Special-word method:
			Three or four points depending on the
			current generator.

		    If all consecutive distances are below epsilon,
		    draw the segments and terminate the branch.

		    At maximum depth, plot the sample points only,
		    without connecting unresolved gaps.
		******************************************************/

		Complex points[4];
		int pointCount = 0;
		bool valid = true;
		bool branchIsSmall = true;

		// Use the selected fixed-point sampling method.
		// Special words and the standard three-point method can produce
		// different detail and performance depending on the parameters.
		if (useSpecialWords)
		    {
		    pointCount = specialCount[node.last];

		    for (int i = 0; i < pointCount; i++)
			{
			if (!Transform(node.matrix,
			    specialFix[i][node.last], points[i]))
			    {
			    valid = false;
			    break;
			    }
			}

		    if (valid)
			{
			for (int i = 1; i < pointCount; i++)
			    {
			    if (std::abs(points[i] - points[i - 1])
				>= epsilon)
				{
				branchIsSmall = false;
				break;
				}
			    }
			}
		    }
		else
		    {
		    // Preserve the existing midpoint stopping test.
		    pointCount = 3;

		    valid = Transform(node.matrix, fix[0][node.last], points[0]) && Transform(node.matrix, fix[1][node.last], points[1]) && Transform(node.matrix, fix[2][node.last], points[2]);

		    if (valid)
			{
			// Both sides of the whorl must be small.
			branchIsSmall = std::abs(points[0] - points[1]) < epsilon && std::abs(points[1] - points[2]) < epsilon;
			}
		    }

		if (!valid)
		    {
		    completed++;
		    stack.pop_back();
		    continue;
		    }

		if (branchIsSmall)
		    {
		    epsilonStops++;
		    for (int i = 1; i < pointCount; i++)
			{
			PlotComplexLine(points[i - 1], points[i], plotColour);
			}

		    plotted++;
		    completed++;
		    stack.pop_back();
		    continue;
		    }

		if (node.depth >= maxDepth)
		    {
		    depthStops++;

		    // Unresolved branch: plot samples only.
		    // Do not join them across a large gap.
		    for (int i = 0; i < pointCount; i++)
			PlotComplexPoint(points[i], plotColour);

		    plotted++;
		    completed++;
		    stack.pop_back();
		    continue;
		    }
                }

            // Each node can have three non-cancelling descendants.
            if (node.nextChild >= 4)
                {
                completed++;
                stack.pop_back();
                continue;
                }

            int next = (node.last + 1 + node.nextChild) % 4;
            node.nextChild++;

            // 0 <-> 2 and 1 <-> 3 are inverse pairs.
            if (next == (node.last + 2) % 4)
                continue;

            DFSNode child = {};

            child.matrix = Multiply(node.matrix, gen[next]);
            Normalise(child.matrix);

            child.last = next;
            child.depth = node.depth + 1;
            child.nextChild = 0;

	    // Preserve the first three generator letters.
	    for (int i = 0; i < 3; i++)
		child.firstGenerators[i] = node.firstGenerators[i];

	    // Record the new letter if it is the second or third.
	    if (node.depth < 3)
		child.firstGenerators[node.depth] = next;

	    stack.push_back(child);
            }

#ifdef _DEBUG
	_snprintf_s(debug, sizeof(debug), _TRUNCATE, "Kleinian root %d: processed=%llu remaining=%zu\n",  rootIndex + 1, rootProcessed, stack.size());
	OutputDebugStringA(debug); 
#endif
        }
/*
	char report[256];

	_snprintf_s(report, sizeof(report), _TRUNCATE, "Kleinian: processed=%llu plotted=%llu epsilonStops=%llu depthStops=%llu", processed, plotted, epsilonStops, depthStops);
	MessageBox(hwnd, report, "Kleinian DFS Diagnostics", MB_OK);
*/
#ifdef _DEBUG
	_snprintf_s(debug, sizeof(debug), _TRUNCATE, "Kleinian DFS: processed=%llu completed=%llu plotted=%llu\n", processed, completed, plotted);

	OutputDebugStringA(debug);

	_snprintf_s(debug, sizeof(debug), _TRUNCATE, "Kleinian stops: epsilon=%llu depth=%llu\n", epsilonStops, depthStops);
	OutputDebugStringA(debug);

	if (haveBounds)
	    {
	    _snprintf_s(debug, sizeof(debug), _TRUNCATE, "Kleinian bounds: xmin=%.15g xmax=%.15g ymin=%.15g ymax=%.15g width=%.15g height=%.15g\n",
		minPlotX, maxPlotX, minPlotY, maxPlotY, maxPlotX - minPlotX, maxPlotY - minPlotY);
	    OutputDebugStringA(debug);
	    }
	else
	    {
	    OutputDebugStringA("Kleinian bounds: no plotted points.\n");
	    }
#endif
    return 0;
    }

#ifdef STOCHASTIC
/**************************************************************************
    RunKleinianStochastic()

    Experimental stochastic Kleinian limit-set renderer.

    Uses Grandma's Recipe to construct four Mobius generators:
        a, b, A = inverse(a), B = inverse(b)

    Random walks apply these transformations to attracting fixed points.
    Unlike DFS, rendering uses a fixed sample count rather than epsilon
    and maximum-depth stopping tests.

    Based on the stochastic approach described by Chris King.

    Initial test version:
        2,000,000 samples
        Deterministic random sequence
        Single-threaded
**************************************************************************/

int COtherFunctions::RunKleinianStochastic()
    {
    typedef std::complex<double> Complex;

    struct Mobius
        {
        Complex a, b, c, d;
        };

    const Complex I(0.0, 1.0);

    const Complex ta(gManp->param[0], gManp->param[1]);
    const Complex tb(gManp->param[2], gManp->param[3]);

    const DWORD colour = (DWORD)gManp->param[5];
    static const DWORD generatorColours[4] = { 1, 2, 3, 4 };

    // Number of stochastic samples requested by the user.
    unsigned long long sampleCount =
	(unsigned long long)gManp->param[4];

    if (sampleCount < 1000ULL)
	sampleCount = 2000000ULL;

    const unsigned int burnIn = 40;
    const unsigned int walkLength = 10000;

    if (mandel_width == 0.0 || ScreenRatio == 0.0)
        return -1;

    /**********************************************************************
        Mobius matrix operations.
    **********************************************************************/

    auto Multiply = [](const Mobius& x, const Mobius& y) -> Mobius
        {
        Mobius r;

        r.a = x.a * y.a + x.b * y.c;
        r.b = x.a * y.b + x.b * y.d;
        r.c = x.c * y.a + x.d * y.c;
        r.d = x.c * y.b + x.d * y.d;

        return r;
        };

    auto Inverse = [](const Mobius& m) -> Mobius
        {
        Complex det = m.a * m.d - m.b * m.c;

        Mobius r;

        r.a = m.d / det;
        r.b = -m.b / det;
        r.c = -m.c / det;
        r.d = m.a / det;

        return r;
        };

    auto IsFinite = [](const Complex& z) -> bool
        {
        return std::isfinite(z.real()) && std::isfinite(z.imag());
        };

    auto Transform = [&](const Mobius& m,
                         const Complex& z,
                         Complex& result) -> bool
        {
        Complex den = m.c * z + m.d;

        if (std::abs(den) < 1.0e-14)
            return false;

        result = (m.a * z + m.b) / den;

        return IsFinite(result);
        };

    /**********************************************************************
        Grandma's Recipe.

        Preserve the same square-root choice as RunKleinianDFS().
    **********************************************************************/

    const Complex discriminant =
        ta * ta * tb * tb -
        Complex(4.0, 0.0) * (ta * ta + tb * tb);

    const Complex tab =
        (ta * tb - std::sqrt(discriminant)) / 2.0;

    const Complex denominator =
        tb * tab - 2.0 * ta + 2.0 * I * tab;

    if (std::abs(denominator) < 1.0e-14)
        {
        MessageBox(hwnd,
            "Invalid stochastic Kleinian parameters.",
            "ManpWIN", MB_ICONEXCLAMATION | MB_OK);
        return -1;
        }

    const Complex z0 = ((tab - 2.0) * tb) / denominator;

    if (std::abs(z0) < 1.0e-14)
        {
        MessageBox(hwnd,
            "Invalid stochastic Kleinian normalisation.",
            "ManpWIN", MB_ICONEXCLAMATION | MB_OK);
        return -1;
        }

    Mobius ab;

    ab.a = tab / 2.0;
    ab.b = (tab - 2.0) / (2.0 * z0);
    ab.c = (tab + 2.0) * z0 / 2.0;
    ab.d = tab / 2.0;

    Mobius b;

    b.a = (tb - 2.0 * I) / 2.0;
    b.b = tb / 2.0;
    b.c = tb / 2.0;
    b.d = (tb + 2.0 * I) / 2.0;

    Mobius B = Inverse(b);
    Mobius a = Multiply(ab, B);
    Mobius A = Inverse(a);

    Mobius gen[4] = { a, b, A, B };

    /**********************************************************************
        Find attracting fixed points for the four generators.

        These are the initial seeds of our random walks.
    **********************************************************************/

    auto FixedPoint = [&](const Mobius& m, Complex& point) -> bool
        {
        Complex tr = m.a + m.d;
        Complex det = m.a * m.d - m.b * m.c;

        Complex discr = std::sqrt(tr * tr - 4.0 * det);

        Complex lambda1 = (tr + discr) / 2.0;
        Complex lambda2 = (tr - discr) / 2.0;

        Complex lambda =
            (std::abs(lambda1) >= std::abs(lambda2))
            ? lambda1 : lambda2;

        if (std::abs(m.c) > 1.0e-14)
            point = (lambda - m.d) / m.c;
        else if (std::abs(lambda - m.a) > 1.0e-14)
            point = m.b / (lambda - m.a);
        else
            return false;

        return IsFinite(point);
        };

    Complex seeds[4];

    for (int k = 0; k < 4; k++)
        {
        if (!FixedPoint(gen[k], seeds[k]))
            {
            MessageBox(hwnd,
                "Unable to calculate stochastic Kleinian fixed points.",
                "ManpWIN", MB_ICONEXCLAMATION | MB_OK);
            return -1;
            }
        }

    /**********************************************************************
	Experimental commutator-orbit starting points.

	Retain the four existing generator fixed points and generate
	another 30 points by repeatedly applying a, b, A, B.

	This is an experimental reconstruction of the starting-point
	approach described by Chris King.
    **********************************************************************/

    Complex orbitSeeds[30];

    Complex orbitPoint = seeds[0];

    for (int i = 0; i < 30; i++)
	{
	Complex next;

	const int generator = i % 4;

	if (!Transform(gen[generator], orbitPoint, next))
	    {
	    MessageBox(hwnd,
		"Unable to construct stochastic commutator orbit.",
		"ManpWIN", MB_ICONEXCLAMATION | MB_OK);
	    return -1;
	    }

	orbitPoint = next;
	orbitSeeds[i] = orbitPoint;
	}

    // Select one of the four original fixed points or 30 orbit points.
    auto GetSeed = [&](unsigned int index) -> Complex
	{
	index %= 34;

	if (index < 4)
	    return seeds[index];

	return orbitSeeds[index - 4];
	};

    /**********************************************************************
        Initialise ManpWIN plotting.
    **********************************************************************/

    Plot.InitPlot(gManp->threshold, TrueCol, &gManp->wpixels,
        gManp->xdots, gManp->ydots,
        gManp->xdots, gManp->ydots,
        Dib->BitsPerPixel, Dib, USEPALETTE);

    xscale = (double)(gManp->xdots - 1) /
        (mandel_width * ScreenRatio);

    yscale = (double)(gManp->ydots - 1) / mandel_width;

    *totpasses = 1;
    *curpass = 1;

    /**********************************************************************
        Deterministic random generator.

        A private generator avoids modifying the application's
        global rand() state.
    **********************************************************************/

    // Use a different random sequence for each rendering.
    unsigned int randomState = (unsigned int)GetTickCount();

    if (randomState == 0)
	randomState = 0x9E3779B9U;

    auto NextRandom = [&]() -> unsigned int
        {
        randomState ^= randomState << 13;
        randomState ^= randomState >> 17;
        randomState ^= randomState << 5;
        return randomState;
        };

    /**********************************************************************
        Stochastic traversal.

        Periodically restart from a fixed point to avoid concentrating
        the whole run in one random orbit.

        The initial iterations after each restart are discarded.
    **********************************************************************/

    Complex z = GetSeed(0);

    unsigned long long plotted = 0;
    unsigned long long invalid = 0;

    unsigned int stepsSinceRestart = 0;
    unsigned int restartNumber = 0;

    // Previous generator in the current random walk.
    // -1 indicates that a new walk is starting.
    int lastGenerator = -1;

    for (unsigned long long n = 0; n < sampleCount; n++)
        {
	if (stepsSinceRestart >= walkLength)
	    {
	    restartNumber++;
	    z = GetSeed(restartNumber);
	    stepsSinceRestart = 0;
	    lastGenerator = -1;
	    }

	// Select one of the four generators, avoiding immediate
	// cancellation by the inverse of the previous generator.
	unsigned int generator;

	do
	    {
	    generator = NextRandom() % 4U;
	    } while (lastGenerator >= 0 && generator == (unsigned int)((lastGenerator + 2) % 4));

	    lastGenerator = (int)generator;

        Complex next;

        if (!Transform(gen[generator], z, next))
            {
            invalid++;
            restartNumber++;
	    z = GetSeed(restartNumber);
            stepsSinceRestart = 0;
            }
        else
            {
            z = next;
            stepsSinceRestart++;

            if (stepsSinceRestart > burnIn)
                {
                const double px = (z.real() - hor) * xscale;
                const double py =
                    (vert + mandel_width - z.imag()) * yscale;

                if (std::isfinite(px) && std::isfinite(py) &&
                    px >= 0.0 && py >= 0.0 &&
                    px < (double)gManp->xdots &&
                    py < (double)gManp->ydots)
                    {
                    DWORD plotColour =
                        (colour == 0)
                        ? generatorColours[generator]
                        : colour;

                    Plot.PlotPoint((WORD)px, (WORD)py, plotColour);
                    plotted++;
                    }
                }
            }

        // Keep the application responsive and allow cancellation.
        if ((n & 2047ULL) == 0)
            {
            _snprintf_s(gManp->QuasiFuchsianStatus,
                MAXLINE, _TRUNCATE,
                "Stochastic, Samples=%llu/%llu, Plotted=%llu",
                n + 1, sampleCount, plotted);

            if (UserData(hwnd) == -1)
                {
                gManp->QuasiFuchsianStatus[0] = '\0';
                return -1;
                }
            }
        }

    _snprintf_s(gManp->QuasiFuchsianStatus,
        MAXLINE, _TRUNCATE,
        "Stochastic, Samples=%llu, Plotted=%llu",
        sampleCount, plotted);

#ifdef _DEBUG
    char debug[256];

    _snprintf_s(debug, sizeof(debug), _TRUNCATE,
        "Kleinian stochastic: samples=%llu plotted=%llu invalid=%llu\n",
        sampleCount, plotted, invalid);

    OutputDebugStringA(debug);
#endif

    return 0;
    }
#endif

