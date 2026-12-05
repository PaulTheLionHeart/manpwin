/*
   DoyleSpirals.cpp - a module for Doyle Spiral Fractals
   Thanks to ChatGPT (Chatty) 

   Written in Microsoft Visual C++ by Paul de Leeuw.
*/

#include <stdio.h>
#include <windowsx.h>
#include <cmath>
#include <complex>
#include <vector>
#include <algorithm>
#include "manp.h"
#include "resource.h"
#include "Complex.h"
#include "preview.h"
#include "fractype.h"
#include "Plot.h"

extern	int	user_data(HWND);

/**************************************************************************
    Doyle Bubble Rendering - Data Structures

    Structures used to store circle geometry and configurable shading
    parameters for experimental soap-bubble rendering.
**************************************************************************/

struct DoyleBubbleCircle
    {
    double x;          // screen x
    double y;          // screen y
    double radius;     // screen radius
    DWORD colourIndex; // palette index / colour selector
    };

struct DoyleBubbleShadeSettings
    {
    double Ambient;
    double Diffuse;
    double Specular;
    double Shininess;

    double LightX;
    double LightY;
    double LightZ;

    double RadiusScale;      // must match the scale used in ownership rendering
    BOOL   DarkenBoundaries; // optional
    double BoundaryFactor;   // e.g. 0.65
    };

/**************************************************************************
    ClampToByte()

    Limit a computed 24-bit colour channel to the valid byte range.
**************************************************************************/

static BYTE ClampToByte(double x)
    {
    if (x < 0.0)
	return 0;
    if (x > 255.0)
	return 255;
    return (BYTE)(x + 0.5);
    }

/**************************************************************************
    NormalizeVector()

    Convert a 3D direction to unit length for the lighting calculation.
**************************************************************************/

static void NormalizeVector(double &x, double &y, double &z)
    {
    double len = sqrt(x * x + y * y + z * z);
    if (len <= 1.0e-12)
	{
	x = 0.0;
	y = 0.0;
	z = 1.0;
	return;
	}

    x /= len;
    y /= len;
    z /= len;
    }

/**************************************************************************
    DrawShadedDoyleBubbleImage()

    Paint the owned Doyle bubble cells into a 24-bit DIB using
    hemisphere normals and diffuse/specular lighting. Mode 14 first
    converts the source palette colour to greyscale. Optional cell
    boundary darkening is controlled by the shading settings.

    This is a visual shading approximation, not a physical soap film.
    Ownership is computed separately by RenderDoyleBubbleCells().
**************************************************************************/

static void DrawShadedDoyleBubbleImage(CDib *Dib, CPlot &Plot, const std::vector<int> &ownerBuffer, const std::vector<DoyleBubbleCircle> &circles, int width, int height, const DoyleBubbleShadeSettings &shade, BOOL silverMode)
    {
    // Bubble shading requires a 24-bit DIB, just like
    // CPlot::DisplayGlossy3DCircle().
    if (Dib == NULL || Dib->BitsPerPixel != 24 || Dib->DibPixels.empty())
	return;

    const size_t stride = ComputeWidthBytes((DWORD)width, 24);

#ifdef _DEBUG
    OutputDebugStringA("Doyle Bubble: Drawing shaded image\r\n");
#endif

    double lx = shade.LightX;
    double ly = shade.LightY;
    double lz = shade.LightZ;
    NormalizeVector(lx, ly, lz);

    // Simple Blinn-Phong half-vector with viewer assumed along +Z.
    double hx = lx;
    double hy = ly;
    double hz = lz + 1.0;
    NormalizeVector(hx, hy, hz);

    for (int py = 0; py < height; py++)
	{
	for (int px = 0; px < width; px++)
	    {
	    int offset = py * width + px;
	    int owner = ownerBuffer[offset];

	    // Background
	    if (owner < 0 || owner >= (int)circles.size())
		{
		continue;
		}

	    const DoyleBubbleCircle &c = circles[owner];

	    BYTE rgb[3];
	    Plot.GetRGB(c.colourIndex, rgb);

	    if (silverMode)
		{
		BYTE grey = (BYTE)(((int)rgb[0] + (int)rgb[1] + (int)rgb[2]) / 3);
		rgb[0] = grey;
		rgb[1] = grey;
		rgb[2] = grey;
		}

	    // Use the same effective radius scale as the ownership pass.
	    double renderRadius = c.radius * shade.RadiusScale;
	    if (renderRadius < 1.0)
		renderRadius = 1.0;

	    // Pixel relative to circle centre, normalized to nominal bubble radius.
	    double dx = ((double)px + 0.5 - c.x) / renderRadius;
	    double dy = ((double)py + 0.5 - c.y) / renderRadius;

	    double rr = dx * dx + dy * dy;

	    // Because the bubble-cell boundary may extend a little outside the source circle,
	    // clamp rather than rejecting.
	    if (rr > 1.0)
		rr = 1.0;

	    // Sphere normal.
	    double nx = dx;
	    double ny = dy;
	    double nz = sqrt((double)(std::max)(0.0, 1.0 - rr));
	    NormalizeVector(nx, ny, nz);

	    double ndotl = nx * lx + ny * ly + nz * lz;
	    if (ndotl < 0.0)
		ndotl = 0.0;

	    double ndoth = nx * hx + ny * hy + nz * hz;
	    if (ndoth < 0.0)
		ndoth = 0.0;

	    double diffuse = shade.Ambient + shade.Diffuse * ndotl;
	    double specular = shade.Specular * pow(ndoth, shade.Shininess);

	    double red = rgb[0] * diffuse + 255.0 * specular;
	    double green = rgb[1] * diffuse + 255.0 * specular;
	    double blue = rgb[2] * diffuse + 255.0 * specular;

	    // Optional boundary emphasis: darken pixels whose neighbours belong to another cell.
	    if (shade.DarkenBoundaries)
		{
		BOOL boundary = FALSE;

		if (px > 0 && ownerBuffer[offset - 1] != owner)
		    boundary = TRUE;
		else if (px + 1 < width && ownerBuffer[offset + 1] != owner)
		    boundary = TRUE;
		else if (py > 0 && ownerBuffer[offset - width] != owner)
		    boundary = TRUE;
		else if (py + 1 < height && ownerBuffer[offset + width] != owner)
		    boundary = TRUE;

		if (boundary)
		    {
		    red *= shade.BoundaryFactor;
		    green *= shade.BoundaryFactor;
		    blue *= shade.BoundaryFactor;
		    }
		}

	    // Write the shaded colour directly into the 24-bit DIB.
	    // DIB scanlines are stored bottom-up.
	    const size_t row = stride * (size_t)(height - 1 - py);

	    BYTE *pixel = Dib->DibPixels.data() + row + (size_t)px * 3;

	    // Plot.GetRGB() supplies the channels in DIB byte order.
	    pixel[0] = ClampToByte(red);
	    pixel[1] = ClampToByte(green);
	    pixel[2] = ClampToByte(blue);
	    }

#ifdef _DEBUG
	if ((py & 63) == 0)
	    {
	    char s[120];

	    _snprintf_s(s, sizeof(s), _TRUNCATE, "Doyle Bubble: Shaded row %d / %d\r\n", py + 1, height);
	    OutputDebugStringA(s);
	    }
#endif
	}

#ifdef _DEBUG
	OutputDebugStringA("Doyle Bubble: Shaded image complete\r\n");
#endif
    }

/**************************************************************************
    BuildBubbleColour

    Legacy palette-to-RGB convenience helper; currently not called.
    The shading function obtains palette colour with Plot.GetRGB().
**************************************************************************/

static void BuildBubbleColour(CPlot& Plot, DWORD colourIndex, BYTE rgb[3])
    {
    BYTE temp[3];

    Plot.GetRGB(colourIndex, temp);

    rgb[0] = temp[0];
    rgb[1] = temp[1];
    rgb[2] = temp[2];
    }

/**************************************************************************
    Render Doyle spiral bubble cells.

    Efficient circle-first power-diagram renderer.

    Each enlarged circle examines only pixels inside its visible
    bounding rectangle. A pixel belongs to the circle with the
    smallest power distance:

	Power = distanceSquared - radiusSquared

    The second pass draws either flat owner colours/boundaries
    (modes 10-11) or shaded 24-bit cells (modes 12-14).

    Oversized circles are excluded by an experimental visibility limit.
    Supports cancellation and OutputDebugString progress messages.
**************************************************************************/

static int RenderDoyleBubbleCells(CPlot& Plot, CDib *Dib, const std::vector<DoyleBubbleCircle>& circles, double radiusScale, BOOL drawBoundaries, HWND hwnd, int renderMode, const SphereLighting& lighting)
    {
    if (Dib == NULL || circles.empty())
	return -1;

    const int width = Dib->DibWidth;
    const int height = Dib->DibHeight;

    if (width <= 0 || height <= 0 || !std::isfinite(radiusScale) || radiusScale <= 0.0)
	return -1;

    const size_t pixelCount = (size_t)width * (size_t)height;

    // Owner of each pixel. -1 means background.
    std::vector<int> owner(pixelCount, -1);

    // Minimum power distance for each pixel.
    // A pixel inside a circle always has power <= 0.
    std::vector<double> bestPower(pixelCount, 0.0);

    unsigned long long pixelsExamined = 0;
    unsigned long long ownershipChanges = 0;

#ifdef _DEBUG
    OutputDebugStringA("Doyle Bubble: Starting circle-first renderer\n");
#endif

    /**********************************************************************
	Pass 1: calculate ownership.

	Work through circles rather than examining every circle
	for every image pixel.
    **********************************************************************/

    for (size_t i = 0; i < circles.size(); i++)
	{
	if ((i & 31) == 0)
	    {
	    if (user_data(hwnd) == -1)
		{
#ifdef _DEBUG
		OutputDebugStringA("Doyle Bubble: Cancelled\n");
#endif
		return -1;
		}
	    }

	const DoyleBubbleCircle& c = circles[i];

	const double cx = c.x;
	const double cy = c.y;
	const double radius = c.radius * radiusScale;

	/**************************************************************************
	    Ignore enormous circles whose power term would dominate the
	    whole image and suppress the visible Doyle bubble structure.
	    This is an experimental visibility filter for the bubble renderer.
	**************************************************************************/

	const double maxBubbleRadius =  (double)(std::max)(width, height) * 0.75;

	if (radius > maxBubbleRadius)
	    {
#ifdef _DEBUG
	    if (i < 10)
		{
		char debug[256];

		_snprintf_s(debug, sizeof(debug), _TRUNCATE, "Doyle Bubble: Skipping giant circle %llu, " "radius=%.3f, limit=%.3f\n", (unsigned long long)i, radius, maxBubbleRadius);
		OutputDebugStringA(debug);
		}
#endif
	    continue;
	    }

	if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(radius) || radius <= 0.0)
	    continue;

	const double r2 = radius * radius;

	if (!std::isfinite(r2))
	    continue;

	// Bounding rectangle in screen coordinates.
	const double left = cx - radius;
	const double right = cx + radius;
	const double top = cy - radius;
	const double bottom = cy + radius;

	// Ignore circles completely outside the image.
	if (right < 0.0 || bottom < 0.0 || left >= width || top >= height)
	    continue;

	// Clip before converting to integer coordinates.
	const int x0 = (int)(std::max)(0.0, std::ceil(left));
	const int x1 = (int)(std::min)((double)(width - 1), std::floor(right));
	const int y0 = (int)(std::max)(0.0, std::ceil(top));
	const int y1 = (int)(std::min)((double)(height - 1), std::floor(bottom));

	if (x0 > x1 || y0 > y1)
	    continue;

	for (int y = y0; y <= y1; y++)
	    {
	    if ((y & 63) == 0)
		{
		if (user_data(hwnd) == -1)
		    {
#ifdef _DEBUG
		    OutputDebugStringA("Doyle Bubble: Cancelled during circle\n");
#endif
		    return -1;
		    }
		}

	    const double dy = (double)y - cy;
	    const double dy2 = dy * dy;

	    const size_t row = (size_t)y * (size_t)width;

	    for (int x = x0; x <= x1; x++)
		{
		const double dx = (double)x - cx;
		const double dist2 = dx * dx + dy2;

		if (dist2 > r2)
		    continue;

		pixelsExamined++;

		const double power = dist2 - r2;
		const size_t pixel = row + (size_t)x;

		if (owner[pixel] == -1 || power < bestPower[pixel])
		    {
		    bestPower[pixel] = power;
		    owner[pixel] = (int)i;
		    ownershipChanges++;
		    }
		}
	    }

#ifdef _DEBUG
	// Report circle-processing progress in Debug builds only.
	// Periodic progress in the Visual Studio Output window.
	if ((i & 127) == 0 || i + 1 == circles.size())
	    {
	    char debug[256];

	    _snprintf_s(debug, sizeof(debug), _TRUNCATE, "Doyle Bubble: %llu / %llu circles, " "Pixels=%llu, Changes=%llu\n", (unsigned long long)(i + 1), (unsigned long long)circles.size(), pixelsExamined, ownershipChanges);
	    OutputDebugStringA(debug);
	    }
#endif
	}

#ifdef _DEBUG
	OutputDebugStringA("Doyle Bubble: Ownership complete. Drawing image\n");
#endif

    /**************************************************************************
	Shaded bubble modes (12-14).

	Mode 12: Classic 3D - diffuse lighting without specular highlights.
	Mode 13: Glossy 3D  - diffuse lighting with specular highlights.
	Mode 14: Silver 3D  - glossy lighting with greyscale colours.

	The ownership buffer is shared by all rendering modes.
    **************************************************************************/

    if (renderMode >= 12 && renderMode <= 14)
	{
	DoyleBubbleShadeSettings shade;

	shade.Ambient = lighting.Ambient;
	shade.Diffuse = lighting.Diffuse;
	shade.Specular = (renderMode == 12) ? 0.0 : lighting.Specular;
	shade.Shininess = lighting.Shininess;

	shade.LightX = lighting.LightX;
	shade.LightY = lighting.LightY;
	shade.LightZ = lighting.LightZ;

	shade.RadiusScale = radiusScale;
	shade.DarkenBoundaries = TRUE;
	shade.BoundaryFactor = 0.65;

	// Mode 14 converts the original palette colours to greyscale.
	BOOL silverMode = (renderMode == 14) ? TRUE : FALSE;

	if (Dib == NULL || Dib->BitsPerPixel != 24)
	    return -1;

	DrawShadedDoyleBubbleImage(Dib, Plot, owner, circles, width, height, shade, silverMode);

	return 0;
	}

    /**********************************************************************
	Pass 2: flat bubble modes 10 and 11.

	Mode 10 plots only coloured ownership boundaries.
	Mode 11 fills each owned pixel with its circle's palette colour.
	The shaded modes returned above; this pass must remain reachable.
    **********************************************************************/

    for (int y = 0; y < height; y++)
	{
	if ((y & 31) == 0 && user_data(hwnd) == -1)
	    {
#ifdef _DEBUG
	    OutputDebugStringA("Doyle Bubble: Cancelled during drawing\n");
#endif
	    return -1;
	    }

	const size_t row = (size_t)y * (size_t)width;

	for (int x = 0; x < width; x++)
	    {
	    const size_t pixel = row + (size_t)x;
	    const int index = owner[pixel];

	    if (index < 0)
		continue;

	    // An edge occurs when a neighbouring pixel has another owner
	    // (or is background). This is needed only for mode 10.
	    bool boundary = false;

	    if (x > 0 && owner[pixel - 1] != index)
		boundary = true;

	    if (x + 1 < width && owner[pixel + 1] != index)
		boundary = true;

	    if (y > 0 && owner[pixel - (size_t)width] != index)
		boundary = true;

	    if (y + 1 < height && owner[pixel + (size_t)width] != index)
		boundary = true;

	    if (renderMode == 10)
		{
		// Outline only.
		if (boundary)
		    Plot.DoPlot((WORD)x, (WORD)y, circles[index].colourIndex);
		}
	    else
		{
		// Filled bubble cell. No black seam.
		Plot.DoPlot((WORD)x, (WORD)y, circles[index].colourIndex);
		}
	    }
	}

#ifdef _DEBUG
    OutputDebugStringA("Doyle Bubble: Rendering complete\n");
#endif

    return 0;
    }

/**************************************************************************
    DoyleSpirals.cpp

    Doyle spiral circle packing.

    Mathematical construction based on the Doyle spiral equations
    described by Jos Leys and the numerical approach of Robin Houston.

    The generated circles may be displayed as outlines, filled circles,
    or shaded 3D spheres using the shared ManpWIN plotting routines.

    Parameters:
	param[0] = Spiral parameter P
	param[1] = Spiral parameter Q
	param[2] = Extent (rows either side of centre)
	param[3] = Rendering mode
		    Circles:
		    0 = Outline
		    1 = Filled
		    2 = Classic 3D
		    3 = Glossy 3D
		    4 = Glossy Silver
		    Hexagons:
		    5 = Outline
		    6 = Filled
		    7 = Classic 3D
		    8 = Glossy 3D
		    9 = Glossy Silver
		    Bubbles:
		    10 = Outline
		    11 = Filled
		    12 = Classic 3D
		    13 = Glossy 3D
		    14 = Glossy Silver
	param[4] = Inversion (0=Off, 1=On)
	param[5] = Light horizontal direction (default -0.45)
	param[6] = Light vertical direction   (default -0.55)
	param[7] = Ambient illumination       (default 0.22)
	param[8] = Gloss shininess            (default 48.0)
	param[9] = Specular strength          (default 0.75)

    Inversion uses a fixed centre (0.5, 0.0) and radius 1.0.

    Glossy rendering uses the configurable SphereLighting structure.
    The classic rendering modes remain available for comparison.

    Written in Microsoft Visual C++ for ManpWIN.
**************************************************************************/

int COtherFunctions::RunDoyleSpirals()
    {
    typedef std::complex<double> Complex;

    struct DoyleCircle
	{
	Complex centre;
	double radius;
	int colour;
	};

//    const double PI = 3.14159265358979323846;

    int p = (int)gManp->param[0];
    int q = (int)gManp->param[1];
    int extent = (int)gManp->param[2];
    int renderMode = (int)gManp->param[3];
    int inversionMode = (int)gManp->param[4];  // 0=Original, 1=Inverted
    double lightX = gManp->param[5];
    double lightY = gManp->param[6];
    double ambient = gManp->param[7];

    SphereLighting lighting;

    lighting.LightX = lightX;
    lighting.LightY = lightY;
    lighting.Ambient = ambient;

    if (!std::isfinite(lighting.LightX))
	lighting.LightX = -0.45;

    if (!std::isfinite(lighting.LightY))
	lighting.LightY = -0.55;

    if (!std::isfinite(lighting.Ambient))
	lighting.Ambient = 0.22;

    if (lighting.Ambient < 0.0)
	lighting.Ambient = 0.0;

    if (lighting.Ambient > 1.0)
	lighting.Ambient = 1.0;

    lighting.Shininess = gManp->param[8];

    if (!std::isfinite(lighting.Shininess) || lighting.Shininess < 1.0)
	lighting.Shininess = 48.0;

    if (lighting.Shininess > 256.0)
	lighting.Shininess = 256.0;

    lighting.Specular = gManp->param[9];

    if (!std::isfinite(lighting.Specular))
	lighting.Specular = 0.75;

    if (lighting.Specular < 0.0)
	lighting.Specular = 0.0;

    if (lighting.Specular > 2.0)
	lighting.Specular = 2.0;

     if (p <= 0 || q <= p || q > 200)
	{
	MessageBox(hwnd, "Doyle Spirals requires 0 < P < Q <= 200.", "ManpWIN", MB_ICONEXCLAMATION | MB_OK);
	return -1;
	}

    if (extent < 1)
	extent = 15;

    if (extent > 100)
	extent = 100;

    if (renderMode < 0 || renderMode > 14)
	renderMode = 0;

    if (mandel_width <= 0.0 || ScreenRatio <= 0.0)
	return -1;

    /**********************************************************************
	Radius-ratio function.

	A = z * exp(i*t)
	B = z^(p/q) * exp(i*(p*t + 2*pi)/q)

	The three neighbouring circles must be mutually tangent.
    **********************************************************************/

    auto RadiusRatio = [&](double z, double t,
	double pp, double qq) -> double
	{
	double w = pow(z, pp / qq);
	double s = (pp * t + 2.0 * PI) / qq;

	double dx = z * cos(t) - w * cos(s);
	double dy = z * sin(t) - w * sin(s);

	double sum = z + w;

	return (dx * dx + dy * dy) / (sum * sum);
	};

    auto Residuals = [&](double z, double t, double& f, double& g)
	{
	double ratio = (double)p / (double)q;

	double w = pow(z, ratio);
	double s = (p * t + 2.0 * PI) / q;

	double r0 = RadiusRatio(z, t, 0.0, 1.0);

	f = r0 - RadiusRatio(z, t, (double)p, (double)q);
	g = r0 - RadiusRatio(w, s, 0.0, 1.0);
	};

    /**********************************************************************
	Solve the tangency equations using a numerical Jacobian
	and damped Newton iteration.
    **********************************************************************/

    double z = 2.0;
    double t = 0.0;
    bool converged = false;

    for (int iteration = 0; iteration < 100; iteration++)
	{
	double f, g;
	Residuals(z, t, f, g);

	if (fabs(f) < 1.0e-12 && fabs(g) < 1.0e-12)
	    {
	    converged = true;
	    break;
	    }

	const double hz = 1.0e-5 * z;
	const double ht = 1.0e-5;

	double fp, gp, fm, gm;

	Residuals(z + hz, t, fp, gp);
	Residuals(z - hz, t, fm, gm);

	double a = (fp - fm) / (2.0 * hz);
	double c = (gp - gm) / (2.0 * hz);

	Residuals(z, t + ht, fp, gp);
	Residuals(z, t - ht, fm, gm);

	double b = (fp - fm) / (2.0 * ht);
	double d = (gp - gm) / (2.0 * ht);

	double det = a * d - b * c;

	if (!std::isfinite(det) || fabs(det) < 1.0e-16)
	    break;

	double dz = (d * f - b * g) / det;
	double dt = (a * g - c * f) / det;

	double step = 1.0;
	bool accepted = false;

	double oldError = fabs(f) + fabs(g);

	for (int attempt = 0; attempt < 30; attempt++)
	    {
	    double nz = z - step * dz;
	    double nt = t - step * dt;

	    if (nz > 1.000001 && std::isfinite(nz) && std::isfinite(nt))
		{
		double nf, ng;
		Residuals(nz, nt, nf, ng);

		if (std::isfinite(nf) && std::isfinite(ng) && fabs(nf) + fabs(ng) < oldError)
		    {
		    z = nz;
		    t = nt;
		    accepted = true;
		    break;
		    }
		}

	    step *= 0.5;
	    }

	if (!accepted)
	    break;
	}

    if (!converged)
	{
	MessageBox(hwnd, "Unable to solve Doyle spiral tangency equations.", "ManpWIN", MB_ICONEXCLAMATION | MB_OK);
	return -1;
	}

    /**********************************************************************
	Construct the two complex spiral multipliers.
    **********************************************************************/

    double ratio = (double)p / (double)q;

    Complex A = std::polar(z, t);
    Complex B = std::polar(pow(z, ratio), (p * t + 2.0 * PI) / q);

    double baseRadius = sqrt(RadiusRatio(z, t, 0.0, 1.0));

    /**********************************************************************
	Generate circles.

	Centre = A^m * B^n
	Radius = baseRadius * |A|^m * |B|^n

	Restrict n to one full period to avoid duplicate circles
	caused by the relation B^q = A^p.
    **********************************************************************/

    std::vector<DoyleCircle> circles;
    circles.reserve((size_t)(2 * extent + 1) * (size_t)q);

    for (int m = -extent; m <= extent; m++)
	{
	if (UserData(hwnd) == -1)
	    return -1;

	Complex Am = std::pow(A, m);
	Complex Bn(1.0, 0.0);

	for (int n = 0; n < q; n++)
	    {
	    Complex centre = Am * Bn;
	    double radius = baseRadius * std::abs(centre);

	    if (std::isfinite(centre.real()) && std::isfinite(centre.imag()) && std::isfinite(radius) && radius > 0.0)
		{
		DoyleCircle c;
		c.centre = centre;
		c.radius = radius;
		c.colour = m + extent + n;

		circles.push_back(c);
		}

	    Bn *= B;
	    }
	}

    /**************************************************************************
	Optional circle inversion.

	Inversion maps circles to circles, preserving tangencies.

	Inversion centre: (0.5, 0.0)
	Inversion radius: 1.0

	This is an experimental starting position.
    **************************************************************************/

    if (inversionMode == 1)
	{
	const Complex inversionCentre(0.5, 0.0);
	const double inversionRadius = 1.0;
	const double inversionRadiusSquared = inversionRadius * inversionRadius;

	for (size_t i = 0; i < circles.size(); i++)
	    {
	    DoyleCircle& c = circles[i];

	    Complex delta = c.centre - inversionCentre;

	    double distanceSquared = std::norm(delta);
	    double radiusSquared = c.radius * c.radius;

	    double denominator = distanceSquared - radiusSquared;

	    // A circle passing through the inversion centre
	    // maps to a straight line.
	    if (fabs(denominator) < 1.0e-12)
		{
		c.radius = 0.0;
		continue;
		}

	    double factor = inversionRadiusSquared / denominator;

	    c.centre = inversionCentre + delta * factor;
	    c.radius = fabs(c.radius * factor);
	    }
	}

    /**********************************************************************
	Sort largest first for ordinary circle/hexagon drawing.
	Bubble modes instead compute pixel ownership independently.
    **********************************************************************/

    std::sort(circles.begin(), circles.end(),
	[](const DoyleCircle& a, const DoyleCircle& b)
	{
	return a.radius > b.radius;
	});

    /**********************************************************************
	Initialise ManpWIN plotting.
    **********************************************************************/

    Plot.InitPlot(gManp->threshold, TrueCol, &gManp->wpixels, gManp->xdots, gManp->ydots, gManp->xdots, gManp->ydots, Dib->BitsPerPixel, Dib, USEPALETTE);

    xscale = (double)(gManp->xdots - 1) / (mandel_width * ScreenRatio);
    yscale = (double)(gManp->ydots - 1) / mandel_width;

    *totpasses = 1;
    *curpass = 1;

    /**************************************************************************
	Experimental soap-bubble rendering.

	Legacy two-circle bubble seam experiment (mode 100).
	Mode 100 is currently unreachable because accepted modes are 0-14.
	Kept as a reference; it is not part of the active bubble renderer.
    **************************************************************************/

    if (renderMode == 100)
	{
	const int width = gManp->xdots;
	const int height = gManp->ydots;

	const int radius = (std::min)(width, height) / 6;
	const int separation = radius * 13 / 10;

	if (radius < 6 || gManp->threshold <= 0)
	    return -1;

	const int centreX = width / 2;
	const int centreY = height / 2;

	Plot.DisplayBubblePair(centreX - separation / 2, centreY, radius, centreX + separation / 2, centreY, radius * 3 / 4, 40 % gManp->threshold, 160 % gManp->threshold, 224 % gManp->threshold, -0.5);  // Straight dividing film	    
	    return 0;
	}

    /**********************************************************************
	Render the generated circles.
    **********************************************************************/

    std::vector<DoyleBubbleCircle> bubbleCircles;

    for (size_t i = 0; i < circles.size(); i++)
	{
	if ((i & 127) == 0 && UserData(hwnd) == -1)
	    return -1;

	const DoyleCircle& c = circles[i];

	double px = (c.centre.real() - hor) * xscale;
	double py = (vert + mandel_width - c.centre.imag()) * yscale;

	double pr = c.radius * fabs(yscale);

	if (!std::isfinite(px) || !std::isfinite(py) || !std::isfinite(pr) || pr < 1.0)
	    continue;

	// Skip circles entirely outside the image.
	if (px + pr < 0.0 || py + pr < 0.0 || px - pr >= gManp->xdots ||
	    py - pr >= gManp->ydots)
	    continue;

	// Avoid unsafe conversions for very large circles.
	if (px < -1000000.0 || px > 1000000.0 || py < -1000000.0 || py > 1000000.0 || pr > 1000000.0)
	    continue;

	int colourIndex = 1 + (c.colour % 254 + 254) % 254;

	int ix = (int)px;
	int iy = (int)py;
	int ir = (int)pr;

	// All bubble modes use the same ownership data; only drawing differs.
	if (renderMode >= 10 && renderMode <= 14)
	    {
	    DoyleBubbleCircle bc;

	    bc.x = ix;
	    bc.y = iy;
	    bc.radius = ir;
	    bc.colourIndex = colourIndex;

	    bubbleCircles.push_back(bc);
	    }
	else
	    {
	    switch (renderMode)
		{
		case 0:
		    Plot.DisplayCircle(ix, iy, ir, colourIndex);
		    break;

		case 1:
		    Plot.DisplayFilledCircle(ix, iy, ir, colourIndex);
		    break;

		case 2:
		    {
		    BYTE rgb[3];
		    Plot.GetRGB(colourIndex, rgb);
		    Plot.Display3DCircle(Dib, ix, iy, ir, rgb);
		    }
		    break;
		case 3:	// glossy colour
		    {
		    BYTE rgb[3];
		    Plot.GetRGB(colourIndex, rgb);
		    Plot.DisplayGlossy3DCircle(Dib, ix, iy, ir, rgb, lighting);
		    }
		    break;

		case 4:	// glossy silver
		    {
		    BYTE rgb[3];
		    Plot.GetRGB(colourIndex, rgb);
		    WORD sum = rgb[0] + rgb[1] + rgb[2];
		    rgb[0] = rgb[1] = rgb[2] = sum / 3;
		    Plot.DisplayGlossy3DCircle(Dib, ix, iy, ir, rgb, lighting);
		    }
		    break;

		case 5:     // Hexagon outline
		    Plot.DisplayHexagon(ix, iy, ir, colourIndex);
		    break;

		case 6:     // Filled hexagon
		    Plot.DisplayFilledHexagon(ix, iy, ir, colourIndex);
		    break;

		case 7:     // Classic 3D hexagon
		    {
		    BYTE rgb[3];
		    Plot.GetRGB(colourIndex, rgb);
		    Plot.Display3DHexagon(Dib, ix, iy, ir, rgb);
		    }
		    break;

		case 8:     // Glossy colour hexagon
		    {
		    BYTE rgb[3];
		    Plot.GetRGB(colourIndex, rgb);
		    Plot.DisplayGlossy3DHexagon(Dib, ix, iy, ir, rgb, lighting);
		    }
		    break;

		case 9:     // Glossy silver hexagon
		    {
		    BYTE rgb[3];
		    Plot.GetRGB(colourIndex, rgb);
		    WORD sum = rgb[0] + rgb[1] + rgb[2];
		    rgb[0] = rgb[1] = rgb[2] = (BYTE)(sum / 3);
		    Plot.DisplayGlossy3DHexagon(Dib, ix, iy, ir, rgb, lighting);
		    }
		    break;


		default:	// fallback
		    Plot.DisplayCircle(ix, iy, ir, colourIndex);
		    break;
		}
	    }
	}

    /**************************************************************************
	Render the Doyle bubble family (modes 10-14).

	All five modes share the same power-diagram ownership calculation.
	The selected mode determines how the resulting cells are drawn.
    **************************************************************************/

    if (renderMode >= 10 && renderMode <= 14)
	{
	BOOL bubbleDrawBoundaries = (renderMode == 10) ? TRUE : FALSE;

	if (RenderDoyleBubbleCells(Plot, Dib, bubbleCircles, 1.10, bubbleDrawBoundaries, hwnd, renderMode, lighting) < 0)
	    return -1;
	}

#ifdef _DEBUG
    char debug[256];

    _snprintf_s(debug, sizeof(debug), _TRUNCATE,
	"Doyle Spirals: P=%d Q=%d A=(%.9g,%.9g) "
	"B=(%.9g,%.9g) radius=%.9g circles=%zu\n",
	p, q, A.real(), A.imag(),
	B.real(), B.imag(),
	baseRadius, circles.size());

    OutputDebugStringA(debug);
#endif

    return 0;
    }
