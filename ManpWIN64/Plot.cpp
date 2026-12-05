/*
    PLOT.CPP - a module to interface screen routines with pixels[].
    
    Written in MICROSOFT VISUAL 'C++' by Paul de Leeuw.
*/

#include <cassert>
#include "Plot.h"
#include "manp.h"

extern	std::atomic<bool> gStopRequested;	// force early exit

///////////////////////////////////////////////////////////////////////
// Explicitly initialize reference members or pointers to null/defaults
///////////////////////////////////////////////////////////////////////

#ifdef _DEBUG
static inline size_t CalcStrideBytes(int width, int bits_per_pixel)
    {
    // WIDTHBYTES already DWORD-aligns
    return (size_t)ComputeWidthBytes((DWORD)width, (DWORD)bits_per_pixel);
    }
#endif

#ifdef _DEBUG
bool CPlot::DebugValidate(const char* where) const
    {
    if (!Dib) {
	OutputDebugStringA(where); OutputDebugStringA(": Dib == null\n");
	return false;
	}

    if (width <= 0 || height <= 0) {
	OutputDebugStringA(where); OutputDebugStringA(": bad dimensions\n");
	return false;
	}

    if (bits_per_pixel != 24) {
	OutputDebugStringA(where); OutputDebugStringA(": only 24bpp supported\n");
	return false;
	}

    const size_t stride = CalcStrideBytes(width, bits_per_pixel);
    const size_t need = stride * (size_t)height;

    if (Dib->DibPixels.size() < need) {
	OutputDebugStringA(where); OutputDebugStringA(": DibPixels too small\n");
	return false;
	}

    if ((flags & USEPALETTE) && !TrueCol) {
	OutputDebugStringA(where); OutputDebugStringA(": TrueCol == null\n");
	return false;
	}
    return true;
    }
#endif

///////////////////////////////////////////////////////////////////////
// Explicitly initialise reference members or pointers to null/defaults
///////////////////////////////////////////////////////////////////////

CPlot::CPlot()
    {
    width = height = xdots = ydots = 0;
    TrueCol = nullptr;
    Dib = nullptr;
    }

CPlot::CPlot(std::vector<float>& wp)
    {
    width = height = xdots = ydots = 0;
    TrueCol = nullptr;
    Dib = nullptr;
    }
    
void	CPlot::InitPlot(long thresholdIn, CTrueCol *TrueColIn, std::vector <float> *wpixelsIn, int xdotsIn, int ydotsIn, int widthIn, int heightIn, int bits_per_pixelIn, CDib *DibIn, int flagsIn)
    {
    threshold = thresholdIn;			// maximun iterations
    TrueCol = TrueColIn;			// palette info
    wpixels = wpixelsIn;			// bind to supplied per-pixel rendering data
    xdots = xdotsIn;
    ydots = ydotsIn; 
    height = heightIn; 
    width = widthIn;
    bits_per_pixel = bits_per_pixelIn;
    flags = flagsIn;
    assert(wpixels != nullptr);
    Dib = DibIn;				// Device Independent Bitmap
    }

/**************************************************************************
	Get values of r, g, b
**************************************************************************/

void	CPlot::GetRGB(DWORD colour, BYTE *rgb)
    {
    DWORD	c;

    c = (colour < MAXPALETTE) ? colour : (colour % MAXPALETTE);				// threshold can be bigger than palette
    *(rgb + 0) = TrueCol->PalettePtr[c].rgbtRed;
    *(rgb + 1) = TrueCol->PalettePtr[c].rgbtGreen;
    *(rgb + 2) = TrueCol->PalettePtr[c].rgbtBlue;
    }

/**************************************************************************
	Get values of r, g, b
**************************************************************************/

void	CPlot::GetRGB(DWORD colour, RGBTRIPLE *rgb)

    {
    DWORD	c;

    c = (colour < MAXPALETTE) ? colour : (colour % MAXPALETTE);				// threshold can be bigger than palette
    rgb->rgbtBlue = TrueCol->PalettePtr[c].rgbtRed;
    rgb->rgbtGreen = TrueCol->PalettePtr[c].rgbtGreen;
    rgb->rgbtRed = TrueCol->PalettePtr[c].rgbtBlue;
    }

/**************************************************************************
	Plot correct pixel according to count, i, j
**************************************************************************/

void	CPlot::PlotPoint(WORD x, WORD y, DWORD colour)
    {
    size_t 	i;
    size_t 	local_width;

    if (AbortRequested())
	return;

    if (x >= width || y >= height)
	{
	return;
	}
    if (Dib->DibPixels.empty())
	{
#ifdef _DEBUG
	OutputDebugStringA("PlotPoint: Pixels are null\n");
#endif
	return;
	}
    if (flags & USEPALETTE)
 	{
	// first do screen
	local_width = ComputeWidthBytes((DWORD)Dib->DibWidth, (DWORD)bits_per_pixel);
	i = (size_t)(Dib->DibHeight - 1 - y) * local_width + (size_t)x * 3;
	if (i + 3 > Dib->DibPixels.size())
	    {
#ifdef _DEBUG
	    OutputDebugStringA("PlotPoint: pixel write out of bounds\n");
#endif
	    return;
	    }
	if (colour == (DWORD)threshold)			// handle inside colour
	    {
	    Dib->DibPixels[i + 0] = (BYTE)TrueCol->InsideBlue;
	    Dib->DibPixels[i + 1] = (BYTE)TrueCol->InsideGreen;
	    Dib->DibPixels[i + 2] = (BYTE)TrueCol->InsideRed;
	    }
	else
	    {
	    BYTE	rgb[3];
	    GetRGB(colour, rgb);
	    if (!Dib->DibPixels.empty())
		memcpy(Dib->DibPixels.data() + i, rgb, 3);
	    }
						    // Now do reference
	i = ((DWORD)y * (DWORD)width) + (DWORD)x;

	if (flags & USEWPIXELS)
	    {
	    if (wpixels == nullptr)
		return;

	    if (x < width && y < ydots)
		{
		const size_t idx = (size_t)y * (size_t)width + (size_t)x;

		if (idx < wpixels->size())
		    (*wpixels)[idx] = (float)colour;
		else
		    return;
		}
	    }
	}
    else
	{
	const size_t LineWidthBytes = ComputeWidthBytes((DWORD)width, (DWORD)bits_per_pixel);
	const size_t offset = (size_t)LineWidthBytes * (size_t)y + (size_t)x * 3;
	if (offset + 3 > Dib->DibPixels.size()) 
	    return;
	memcpy(Dib->DibPixels.data() + offset, &colour, 3);
	}
    }

/**************************************************************************
	Plot correct pixel according to count, i, j
**************************************************************************/

void	CPlot::OutRGBpoint(WORD x, WORD y, RGBTRIPLE colour)
    {
    size_t 	i;
    size_t 	local_width;
    // first do screen
    // bounds check
    if (x >= Dib->DibWidth || y >= Dib->DibHeight)
	return;
    local_width = ComputeWidthBytes(Dib->DibWidth, Dib->BitsPerPixel);
    i = (size_t)(Dib->DibHeight - 1 - y) * local_width + (size_t)x * 3;
    if (i + 3 > Dib->DibPixels.size())
	{
#ifdef _DEBUG
	OutputDebugStringA("PlotPoint: pixel write out of bounds\n");
#endif
	return;
	}
    if (!Dib->DibPixels.empty())
	memcpy(Dib->DibPixels.data() + i, &colour, 3);
    }

/**************************************************************************
	Get the colour of a point
**************************************************************************/

DWORD	CPlot::GetColour(WORD x, WORD y)
    {
    DWORD	i, value = 0L;

    assert(wpixels != nullptr);
    if (x >= width || y >= height)
	return 0L;
    i = ((long)y * (long)xdots) + (long)x;

    if (x >= 0 && x < xdots/* - 1*/ && y >= 0 && y < ydots - 1)
	{
	if (i < wpixels->size())
	    {
	    if (wpixels)
		value = (((DWORD)((*wpixels)[i]) & 0x7fffffff));
	    else 
		{
#ifdef _DEBUG
		OutputDebugStringA("GetColour: pixel co-ordinate out of bounds\n");
#endif
		value = 0L;
		}
	    }
	else
	    {
#ifdef _DEBUG
	    OutputDebugStringA("GetColour: pixel co-ordinate out of bounds\n");
#endif
	    value = 0L;
	    }
	}
    return value;
    }

/**************************************************************************
	Get the colour of a point and pixel status flags
**************************************************************************/

DWORD CPlot::GetColour(WORD x, WORD y, BYTE &flags)
    {
    flags = PIXEL_NORMAL;

    assert(wpixels != nullptr);
    if (x >= width || y >= height)
	return 0L;

    long i = ((long)y * (long)width) + (long)x;

    if (!(x >= 0 && x < width && y >= 0 && y < ydots - 1))
	return 0L;

    if (i >= wpixels->size())
	return 0L;

    if (i >= gManp->PixelFlags.size())
	return 0L;

    float v = (*wpixels)[i];

    if (gManp->PixelFlags[i] & PIXEL_SPECIAL)
	{
	flags |= PIXEL_SPECIAL;
	return (DWORD)TESS_SPECIAL_COLOUR;	// unique ID for comparisons
	}

    if (gManp->PixelFlags[i] & PIXEL_INSIDE)
	{
	flags |= PIXEL_INSIDE;
	return (DWORD)threshold;		// behaves like max iter
	}

    DWORD value = ((DWORD)v & 0x7fffffff);

    if (value > (DWORD)threshold)
	value = threshold;

    return value;
    }

/**************************************************************************
	Do correct put_line
**************************************************************************/

void CPlot::OutputLine(WORD x0, WORD line, WORD length, DWORD *buffer)
    {
    if (AbortRequested())
	return;

    assert(wpixels != nullptr);
    if (Dib == nullptr || buffer == nullptr)
	return;

    if (Dib->DibPixels.empty())
	return;

    if (wpixels->size() != Dib->DibHeight * Dib->DibWidth)
	return;

    if (line >= Dib->DibHeight || x0 >= Dib->DibWidth)
	return;

    // 'length' is inclusive because the loop writes j = 0 .. length.
    // Therefore the last x written is x0 + length.
    if ((DWORD)x0 + (DWORD)length >= (DWORD)Dib->DibWidth)
	length = (WORD)(Dib->DibWidth - 1 - x0);

    const size_t stride = ComputeWidthBytes((DWORD)width, (DWORD)bits_per_pixel);

    size_t i = ((size_t)(height - 1 - line) * stride) + ((size_t)x0 * 3);
    size_t k = ((size_t)line * (size_t)width) + (size_t)x0;

    const size_t pixelsToWrite = (size_t)length + 1;

    if (i + pixelsToWrite * 3 > Dib->DibPixels.size())
	{
#ifdef _DEBUG
	OutputDebugStringA("OutputLine: DibPixels write out of bounds\n");
#endif
	return;
	}

    if (k + pixelsToWrite > wpixels->size())
	{
#ifdef _DEBUG
	OutputDebugStringA("OutputLine: wpixels write out of bounds\n");
#endif
	return;
	}

    for (WORD j = 0; j <= length; ++j)
	{
	DWORD value = buffer[j];

	(*wpixels)[k++] = (float)value;

	if (value == (DWORD)threshold)
	    {
	    Dib->DibPixels[i + 0] = (BYTE)TrueCol->InsideBlue;
	    Dib->DibPixels[i + 1] = (BYTE)TrueCol->InsideGreen;
	    Dib->DibPixels[i + 2] = (BYTE)TrueCol->InsideRed;
	    }
	else
	    {
	    BYTE rgb[3];
	    GetRGB(value, rgb);
	    memcpy(Dib->DibPixels.data() + i, rgb, 3);
	    }

	i += 3;
	}
    }

/**************************************************************************
	Refresh Screen
**************************************************************************/

void	CPlot::RefreshScreen(void)

    {
    size_t 	local_width;
    size_t 	k, i;
    WORD	j, m;
    size_t 	n;

    assert(wpixels != nullptr);
    for (j = 0; j < height - 1; ++j)
	{
	local_width = ComputeWidthBytes((DWORD)width, (DWORD)bits_per_pixel);
	i = ((long) (height - 1 - j) * (long) (local_width + 3 - ((local_width - 1) % 4)));
	if (i + 3 > Dib->DibPixels.size()) 
	    {
#ifdef _DEBUG
	    OutputDebugStringA("PlotPoint: pixel write out of bounds\n");
#endif
	    return;
	    }
	k = ((long) j * (long) width);
	for (m = 0L; m < width; ++m)
	    {
	    n = ((DWORD) ((*wpixels)[k + m]));
	    if (n >= (DWORD)(threshold) && TrueCol->inside_colour > 0)		// inside colour
		{
		Dib->DibPixels[i + m * 3 + 0] = (BYTE)TrueCol->InsideBlue;
		Dib->DibPixels[i + m * 3 + 1] = (BYTE)TrueCol->InsideGreen;
		Dib->DibPixels[i + m * 3 + 2] = (BYTE)TrueCol->InsideRed;
		}
	    else
		{
		n = ((DWORD) ((*wpixels)[k + m]) % MAXPALETTE);
		Dib->DibPixels[i + m * 3 + 0] = TrueCol->PalettePtr[n].rgbtRed;
		Dib->DibPixels[i + m * 3 + 1] = TrueCol->PalettePtr[n].rgbtGreen;
		Dib->DibPixels[i + m * 3 + 2] = TrueCol->PalettePtr[n].rgbtBlue;
		}
	    }
        }
    }

/*---------------------------------------------------------------------
	Display a Circle (based on Michener's Algorithm)
-------------------------------------------------------------------*/

void	CPlot::DoPlot(int x, int y, DWORD colour)
    {
    if (AbortRequested())
	return;
    if (x >= 0 && y >= 0 && x < xdots && y < ydots)				// allow underflow testing
	PlotPoint(x, y, colour);
    }

void	CPlot::DisplayCircle(int centrex, int centrey, int radius, DWORD colour)

    {
    int	x, y, d, i;

    i = x = 0;
    y = radius;
    d = 3 - 2 * radius;

    while (x <= y)							// draw 8 points per iteration...uses best symmetry
	{
	DoPlot(centrex + x, centrey + y, colour);
	DoPlot(centrex - x, centrey + y, colour);
	DoPlot(centrex + x, centrey - y, colour);
	DoPlot(centrex - x, centrey - y, colour);
	DoPlot(centrex + y, centrey + x, colour);
	DoPlot(centrex - y, centrey + x, colour);
	DoPlot(centrex + y, centrey - x, colour);
	DoPlot(centrex - y, centrey - x, colour);
	if (d < 0)
	    d = d + 4 * x + 6;					// update error term
	else
	    {
	    d = d + 4 * (x - y) + 10;
	    y--;
	    }
	x++;
	}
    }

/*---------------------------------------------------------------------
	Display a filled Circle
-------------------------------------------------------------------*/

void	CPlot::DisplayFilledCircle(int centrex, int centrey, int radius, DWORD colour)

    {
    int x, y;

    for (x = -radius; x <= radius; x++)
	{
	if (x + centrex < 0 || x + centrex >= xdots)
	    continue;
	int height = (int)sqrt((double)(radius * radius) - (double)(x * x));

	for (y = -height; y <= height; y++)
	    {
	    if (y + centrey < 0 || y + centrey >= ydots || x + centrex < 0 || x + centrex >= xdots)
		continue;
	    DoPlot(x + centrex, y + centrey, colour);
	    }
	}
    }

/*-----------------------------------------
	Sexy 3D Circle
-----------------------------------------*/

int	CPlot::Display3DCircle(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour)
    {
    int		i, x, y;
    size_t 	address;
    BYTE	temp[6];

    for (x = -radius; x <= radius; x++)
	{
	if (x + centrex < 0 || x + centrex >= Dib3D->DibWidth)
	    continue;
	int height = (int)sqrt((double)(radius * radius) - (double)(x * x));

	for (y = -height; y <= height; y++)
	    {
	    if (y + centrey < 0 || y + centrey >= Dib3D->DibHeight)
		continue;
	    address = (ComputeWidthBytes((DWORD)Dib3D->DibWidth, (DWORD)bits_per_pixel) * (Dib3D->DibHeight - 1 - y - centrey));
	    memcpy(temp + 3, colour, 3);
	    if (radius != 0)
		{
		for (i = 0; i < 3; i++)
		    temp[i] = (BYTE)((((DWORD)temp[i + 3]) * (DWORD)(x + radius)) / (long)(radius * 2));				// make look 3D
		memcpy(Dib3D->DibPixels.data() + address + (x + centrex) * 3L, temp, 3);
		}
	    }
	}
    return 0;
    }

/**************************************************************************
    Display a glossy, illuminated 3D sphere.

    Uses spherical surface normals, diffuse lighting and a
    specular highlight.

    Light direction: upper-left, towards the viewer.

    The original Display3DCircle() remains unchanged.

    Designed for 24-bit DIBs.
**************************************************************************/

int CPlot::DisplayGlossy3DCircle(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour, const SphereLighting& lighting)
    {
    if (Dib3D == NULL || colour == NULL || radius <= 0)
	return -1;

    if (Dib3D->BitsPerPixel != 24)
	return -1;

    const int width = Dib3D->DibWidth;
    const int height = Dib3D->DibHeight;

    if (width <= 0 || height <= 0 || Dib3D->DibPixels.empty())
	return -1;

    const size_t stride = ComputeWidthBytes((DWORD)width, 24);

    // Clip the circle to the image.
    const long long left = (long long)centrex - radius;
    const long long right = (long long)centrex + radius;
    const long long top = (long long)centrey - radius;
    const long long bottom = (long long)centrey + radius;

    if (right < 0 || bottom < 0 || left >= width || top >= height)
	return 0;

    const int x0 = (int)(left < 0 ? 0 : left);
    const int x1 = (int)(right >= width ? width - 1 : right);
    const int y0 = (int)(top < 0 ? 0 : top);
    const int y1 = (int)(bottom >= height ? height - 1 : bottom);

    const double invRadius = 1.0 / (double)radius;

    // Normalised light direction.
// Normalise the supplied light direction.
    double lx = lighting.LightX;
    double ly = lighting.LightY;
    double lz = lighting.LightZ;

    double lightLength = sqrt(lx * lx + ly * ly + lz * lz);

    if (!std::isfinite(lightLength) || lightLength <= 0.0)
	return -1;

    lx /= lightLength;
    ly /= lightLength;
    lz /= lightLength;

    // Blinn-Phong halfway vector between light and viewer.
    const double hLength = sqrt(lx * lx + ly * ly + (lz + 1.0) * (lz + 1.0));

    const double hx = lx / hLength;
    const double hy = ly / hLength;
    const double hz = (lz + 1.0) / hLength;

    const double ambient = lighting.Ambient;
    const double diffuseStrength = lighting.Diffuse;
    const double specularStrength = lighting.Specular;
    const double shininess = lighting.Shininess;

    for (int py = y0; py <= y1; py++)
	{
	const double ny = (py - centrey) * invRadius;
	const double ny2 = ny * ny;

	const size_t row = stride * (size_t)(height - 1 - py);

	for (int px = x0; px <= x1; px++)
	    {
	    const double nx = (px - centrex) * invRadius;
	    const double r2 = nx * nx + ny2;

	    if (r2 > 1.0)
		continue;

	    // Surface normal of the visible hemisphere.
	    const double nz = sqrt(1.0 - r2);

	    // Lambertian diffuse lighting.
	    double diffuse = nx * lx + ny * ly + nz * lz;

	    if (diffuse < 0.0)
		diffuse = 0.0;

	    // Blinn-Phong specular reflection.
	    double specular = nx * hx + ny * hy + nz * hz;

	    if (specular < 0.0)
		specular = 0.0;

	    specular = specularStrength * pow(specular, shininess);
	    const double brightness = ambient + diffuseStrength * diffuse;

	    BYTE *pixel = Dib3D->DibPixels.data() + row + (size_t)px * 3;

	    for (int channel = 0; channel < 3; channel++)
		{
		double value = (double)colour[channel] * brightness + 255.0 * specular;

		if (value > 255.0)
		    value = 255.0;

		if (value < 0.0)
		    value = 0.0;

		pixel[channel] = (BYTE)(value + 0.5);
		}
	    }
	}

    return 0;
    }

/**************************************************************************
    Display glossy sphere using default lighting.
**************************************************************************/

int CPlot::DisplayGlossy3DCircle(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour)
    {
    return DisplayGlossy3DCircle(Dib3D, centrex, centrey, radius, colour, SphereLighting());
    }

/**************************************************************************
    Display a regular hexagon outline.

    The radius is the distance from the centre to each vertex,
    equivalent to the circumradius of the hexagon.

    Uses ManpWIN's existing DoPlot() function.
**************************************************************************/

void CPlot::DisplayHexagon(int centrex, int centrey, int radius, DWORD colour)
    {
    if (radius <= 0)
	{
	if (centrex >= 0 && centrex < xdots && centrey >= 0 && centrey < ydots)
	    DoPlot(centrex, centrey, colour);
	return;
	}

    struct HexPoint
	{
	int x;
	int y;
	};

    HexPoint vertices[6];

    // Calculate six vertices, with a vertex pointing right.
    for (int i = 0; i < 6; i++)
	{
	double angle = (double)i * PI / 3.0;

	vertices[i].x = centrex + (int)round(radius * cos(angle));
	vertices[i].y = centrey + (int)round(radius * sin(angle));
	}

    // Connect consecutive vertices using Bresenham's algorithm.
    for (int i = 0; i < 6; i++)
	{
	int x0 = vertices[i].x;
	int y0 = vertices[i].y;

	int x1 = vertices[(i + 1) % 6].x;
	int y1 = vertices[(i + 1) % 6].y;

	int dx = abs(x1 - x0);
	int dy = abs(y1 - y0);

	int sx = (x0 < x1) ? 1 : -1;
	int sy = (y0 < y1) ? 1 : -1;

	int err = dx - dy;

	while (true)
	    {
	    if (x0 >= 0 && x0 < xdots && y0 >= 0 && y0 < ydots)
		DoPlot(x0, y0, colour);

	    if (x0 == x1 && y0 == y1)
		break;

	    int e2 = 2 * err;

	    if (e2 > -dy)
		{
		err -= dy;
		x0 += sx;
		}

	    if (e2 < dx)
		{
		err += dx;
		y0 += sy;
		}
	    }
	}
    }

/**************************************************************************
    Display a filled regular hexagon.

    The radius is the distance from the centre to a vertex.
    The orientation matches DisplayHexagon(), with vertices
    pointing left and right.

    Uses the existing ManpWIN palette plotting machinery.
**************************************************************************/

void CPlot::DisplayFilledHexagon(int centrex, int centrey, int radius, DWORD colour)
    {
    if (radius < 0 || xdots <= 0 || ydots <= 0)
	return;

    if (radius == 0)
	{
	if (centrex >= 0 && centrex < xdots && centrey >= 0 && centrey < ydots)
	    DoPlot(centrex, centrey, colour);
	return;
	}

    const double root3 = 1.7320508075688772935;
    const double halfHeight = root3 * radius * 0.5;

    const double top = (double)centrey - halfHeight;
    const double bottom = (double)centrey + halfHeight;

    if (bottom < 0.0 || top >= ydots || (double)centrex + radius < 0.0 || (double)centrex - radius >= xdots)
	return;

    const int y0 = (int)max(0.0, std::ceil(top));
    const int y1 = (int)min((double)(ydots - 1),
	std::floor(bottom));

    for (int y = y0; y <= y1; y++)
	{
	const double dy = fabs((double)y - centrey);
	const double halfWidth = radius - dy / root3;

	const double left = (double)centrex - halfWidth;
	const double right = (double)centrex + halfWidth;

	if (right < 0.0 || left >= xdots)
	    continue;

	const int x0 = (int)max(0.0, std::ceil(left));
	const int x1 = (int)min((double)(xdots - 1),
	    std::floor(right));

	for (int x = x0; x <= x1; x++)
	    DoPlot(x, y, colour);
	}
    }

/**************************************************************************
    Display a classic 3D shaded hexagon.

    Uses the same left-to-right lighting gradient as the original
    Display3DCircle(), restricted to a regular hexagonal boundary.

    Requires a 24-bit DIB.
**************************************************************************/

int CPlot::Display3DHexagon(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour)
    {
    if (Dib3D == NULL || colour == NULL || radius <= 0)
	return -1;

    if (Dib3D->BitsPerPixel != 24 ||
	Dib3D->DibPixels.empty())
	return -1;

    const int width = Dib3D->DibWidth;
    const int height = Dib3D->DibHeight;

    if (width <= 0 || height <= 0)
	return -1;

    const size_t stride = ComputeWidthBytes((DWORD)width, 24);

    if (Dib3D->DibPixels.size() / stride < (size_t)height)
	return -1;

    const double root3 = 1.7320508075688772935;
    const double halfHeight = root3 * radius * 0.5;

    const double top = (double)centrey - halfHeight;
    const double bottom = (double)centrey + halfHeight;

    if (bottom < 0.0 || top >= height ||
	(double)centrex + radius < 0.0 ||
	(double)centrex - radius >= width)
	return 0;

    const int y0 = (int)max(0.0, std::ceil(top));
    const int y1 = (int)min((double)(height - 1),
	std::floor(bottom));

    for (int y = y0; y <= y1; y++)
	{
	const double dy = fabs((double)y - centrey);
	const double halfWidth = radius - dy / root3;

	const double left = (double)centrex - halfWidth;
	const double right = (double)centrex + halfWidth;

	if (right < 0.0 || left >= width)
	    continue;

	const int x0 = (int)max(0.0, std::ceil(left));
	const int x1 = (int)min((double)(width - 1),
	    std::floor(right));

	BYTE *row = Dib3D->DibPixels.data() +
	    stride * (size_t)(height - 1 - y);

	for (int x = x0; x <= x1; x++)
	    {
	    const double brightness =
		((double)x - centrex + radius) /
		(2.0 * radius);

	    BYTE *pixel = row + (size_t)x * 3;

	    for (int channel = 0; channel < 3; channel++)
		{
		double value = colour[channel] * brightness;

		if (value < 0.0)
		    value = 0.0;
		if (value > 255.0)
		    value = 255.0;

		pixel[channel] = (BYTE)(value + 0.5);
		}
	    }
	}

    return 0;
    }

/**************************************************************************
    Display a glossy 3D hexagon using default lighting.

    The configurable overload contains the rendering engine.
**************************************************************************/

int CPlot::DisplayGlossy3DHexagon(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour)
    {
    return DisplayGlossy3DHexagon(Dib3D,
	centrex, centrey, radius, colour, SphereLighting());
    }


/**************************************************************************
    Display a glossy, illuminated 3D hexagon.

    Uses spherical surface normals, diffuse lighting and a
    Blinn-Phong specular highlight within a hexagonal boundary.

    Lighting parameters are supplied through SphereLighting.

    Requires a 24-bit DIB.
**************************************************************************/

int CPlot::DisplayGlossy3DHexagon(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour,
    const SphereLighting& lighting)
    {
    if (Dib3D == NULL || colour == NULL || radius <= 0)
	return -1;

    if (Dib3D->BitsPerPixel != 24 || Dib3D->DibPixels.empty())
	return -1;

    const int width = Dib3D->DibWidth;
    const int height = Dib3D->DibHeight;

    if (width <= 0 || height <= 0)
	return -1;

    const size_t stride = ComputeWidthBytes((DWORD)width, 24);

    if (Dib3D->DibPixels.size() / stride < (size_t)height)
	return -1;

    // Normalise the supplied light direction.
    double lx = lighting.LightX;
    double ly = lighting.LightY;
    double lz = lighting.LightZ;

    const double lightLength =
	sqrt(lx * lx + ly * ly + lz * lz);

    if (!std::isfinite(lightLength) || lightLength <= 0.0)
	return -1;

    lx /= lightLength;
    ly /= lightLength;
    lz /= lightLength;

    // Halfway vector between light and viewer.
    double hx = lx;
    double hy = ly;
    double hz = lz + 1.0;

    const double halfLength = sqrt(hx * hx + hy * hy + hz * hz);
    const bool hasSpecularDirection = std::isfinite(halfLength) && halfLength > 1.0e-12;

    if (hasSpecularDirection)
	{
	hx /= halfLength;
	hy /= halfLength;
	hz /= halfLength;
	}

    const double ambient = lighting.Ambient;
    const double diffuseStrength = lighting.Diffuse;
    const double specularStrength = lighting.Specular;
    const double shininess = lighting.Shininess;

    if (!std::isfinite(ambient) || !std::isfinite(diffuseStrength) || !std::isfinite(specularStrength) || !std::isfinite(shininess) || shininess < 0.0)
	return -1;

    const double root3 = 1.7320508075688772935;
    const double halfHeight = root3 * radius * 0.5;
    const double invRadius = 1.0 / (double)radius;

    const double top = (double)centrey - halfHeight;
    const double bottom = (double)centrey + halfHeight;

    if (bottom < 0.0 || top >= height || (double)centrex + radius < 0.0 || (double)centrex - radius >= width)
	return 0;

    const int y0 = (int)max(0.0, std::ceil(top));
    const int y1 = (int)min((double)(height - 1),
	std::floor(bottom));

    for (int y = y0; y <= y1; y++)
	{
	const double dy = (double)y - centrey;
	const double ny = dy * invRadius;
	const double halfWidth = radius - fabs(dy) / root3;

	const double left = (double)centrex - halfWidth;
	const double right = (double)centrex + halfWidth;

	if (right < 0.0 || left >= width)
	    continue;

	const int x0 = (int)max(0.0, std::ceil(left));
	const int x1 = (int)min((double)(width - 1),
	    std::floor(right));

	BYTE *row = Dib3D->DibPixels.data() +
	    stride * (size_t)(height - 1 - y);

	for (int x = x0; x <= x1; x++)
	    {
	    const double nx = ((double)x - centrex) * invRadius;
	    const double r2 = nx * nx + ny * ny;

	    // The hexagon lies inside the original circle.
	    // Clamp minor floating-point rounding at the vertices.
	    const double nz = sqrt(max(0.0, 1.0 - r2));

	    double diffuse = nx * lx + ny * ly + nz * lz;

	    if (diffuse < 0.0)
		diffuse = 0.0;

	    double specular = 0.0;

	    if (hasSpecularDirection)
		{
		double reflection = nx * hx + ny * hy + nz * hz;

		if (reflection > 0.0)
		    specular = specularStrength * pow(reflection, shininess);
		}

	    const double brightness = ambient + diffuseStrength * diffuse;

	    BYTE *pixel = row + (size_t)x * 3;

	    for (int channel = 0; channel < 3; channel++)
		{
		double value = colour[channel] * brightness + 255.0 * specular;

		if (value > 255.0)
		    value = 255.0;
		if (value < 0.0)
		    value = 0.0;

		pixel[channel] = (BYTE)(value + 0.5);
		}
	    }
	}

    return 0;
    }


/**************************************************************************
    Display a pair of joined soap-bubble outlines.

    Experimental rendering:
        - Two overlapping circular outlines
        - Hidden arcs removed
        - One shared dividing film
        - Curvature controlled independently of bubble radii

    Curvature:
         0.0 = Straight dividing film
        >0.0 = Curve towards bubble 2
        <0.0 = Curve towards bubble 1

    Curvature is the signed sagitta as a fraction of the
    common chord's half-length.

    This is a geometric approximation, not a complete
    physical soap-film simulation.

    Uses ManpWIN's existing DoPlot() function.
**************************************************************************/

void CPlot::DisplayBubblePair(int x1, int y1, int r1, int x2, int y2, int r2, DWORD colour1, DWORD colour2, DWORD seamColour, double curvature)
    {
    if (r1 <= 0 || r2 <= 0 || xdots <= 0 || ydots <= 0)
        return;

    const double dx = (double)x2 - x1;
    const double dy = (double)y2 - y1;
    const double d = sqrt(dx * dx + dy * dy);

    // The circles must intersect at two distinct points.
    if (d <= 0.0 || d >= (double)r1 + r2 || d <= fabs((double)r1 - r2))
        return;

    const double rr1 = (double)r1 * r1;
    const double rr2 = (double)r2 * r2;

    // Unit vector from bubble 1 towards bubble 2.
    const double ux = dx / d;
    const double uy = dy / d;

    // Intersection chord midpoint.
    const double a = (rr1 - rr2 + d * d) / (2.0 * d);

    const double mx = x1 + a * ux;
    const double my = y1 + a * uy;

    // Half-length of the common chord.
    const double h2 = rr1 - a * a;
    const double h = sqrt((std::max)(0.0, h2));

    // Limit experimental curvature.
    if (!std::isfinite(curvature))
        curvature = 0.0;

    if (curvature > 0.8)
        curvature = 0.8;

    if (curvature < -0.8)
        curvature = -0.8;

    const double sagitta = curvature * h;

    const bool curved =
        fabs(sagitta) > 1.0e-9 && h > 0.0;

    double seamX = 0.0;
    double seamY = 0.0;
    double seamRadius = 0.0;

    if (curved)
        {
        // Signed radius places the centre on the
        // opposite side of the chord from the bulge.
        const double signedRadius = (h * h + sagitta * sagitta) / (2.0 * sagitta);

        seamRadius = fabs(signedRadius);

        const double offset = sagitta - signedRadius;

        seamX = mx + ux * offset;
        seamY = my + uy * offset;
        }

    // Combined bounding rectangle.
    const double left = (std::min)((double)x1 - r1, (double)x2 - r2);
    const double right = (std::max)((double)x1 + r1, (double)x2 + r2);
    const double top = (std::min)((double)y1 - r1, (double)y2 - r2);
    const double bottom = (std::max)((double)y1 + r1, (double)y2 + r2);

    if (right < 0.0 || bottom < 0.0 || left >= xdots || top >= ydots)
        return;

    const int x0 = (int)(std::max)(0.0, ceil(left));
    const int xEnd = (int)(std::min)((double)(xdots - 1), floor(right));
    const int y0 = (int)(std::max)(0.0, ceil(top));
    const int yEnd = (int)(std::min)((double)(ydots - 1), floor(bottom));

    const double edgeWidth = 0.75;
    const double seamWidth = 0.75;

    for (int y = y0; y <= yEnd; y++)
        {
        for (int x = x0; x <= xEnd; x++)
            {
            const double ax = (double)x - x1;
            const double ay = (double)y - y1;

            const double bx = (double)x - x2;
            const double by = (double)y - y2;

            const double da2 = ax * ax + ay * ay;
            const double db2 = bx * bx + by * by;

            const bool inside1 = da2 <= rr1;
            const bool inside2 = db2 <= rr2;

            // Visible outer boundary of bubble 1.
            if (!inside2 && fabs(sqrt(da2) - r1) <= edgeWidth)
                {
                DoPlot(x, y, colour1);
                continue;
                }

            // Visible outer boundary of bubble 2.
            if (!inside1 && fabs(sqrt(db2) - r2) <= edgeWidth)
                {
                DoPlot(x, y, colour2);
                continue;
                }

            // The shared dividing film lies inside
            // the intersection of the original circles.
            if (!inside1 || !inside2)
                continue;

            if (!curved)
                {
                // Straight radical-axis dividing film.
                const double distance = fabs((da2 - rr1) - (db2 - rr2)) / (2.0 * d);

                if (distance <= seamWidth)
                    DoPlot(x, y, seamColour);
                }
            else
                {
                // Curved circular dividing film.
                const double sx = (double)x - seamX;
                const double sy = (double)y - seamY;

                const double distance = sqrt(sx * sx + sy * sy);

                // Keep only the short arc on the
                // bulging side of the seam circle.
                const double side = sx * ux + sy * uy;

                const bool correctSide = (sagitta > 0.0) ? (side >= 0.0) : (side <= 0.0);

                if (correctSide && fabs(distance - seamRadius) <= seamWidth)
                    DoPlot(x, y, seamColour);
                }
            }
        }
    }

/**************************************************************************
	Point plotting for filter
***************************************************************************/

void	CPlot::FilterPoint(WORD x, WORD y, DWORD colour, RGBTRIPLE *FilterRGB)	 
    {
    assert(wpixels != nullptr);
    if (AbortRequested())
	return;

    if (Dib == nullptr)
	return;

    if (FilterRGB == nullptr)
	return;

    if (x >= xdots || y >= ydots)
	return;

    if (Dib->BitsPerPixel != 24)
	return;

    const size_t widthBytes = ComputeWidthBytes((DWORD)xdots, (DWORD)Dib->BitsPerPixel);
    const size_t address = widthBytes * (size_t)(ydots - y - 1);
    const size_t dibOffset = address + ((size_t)x * 3u);

    if (dibOffset + 3u > Dib->DibPixels.size())
	{
	char buf[256];

	sprintf_s(buf,
	    "FilterPoint overflow: x=%u y=%u xdots=%d ydots=%d widthBytes=%zu address=%zu offset=%zu size=%zu\n",
	    x, y, xdots, ydots, widthBytes, address, dibOffset, Dib->DibPixels.size());
	OutputDebugStringA(buf);
	return;
	}

    BYTE *p = Dib->DibPixels.data() + dibOffset;
    for (int i = 0; i < 3; i++)
	p[i] = ((BYTE *)FilterRGB)[2 - i];
    const size_t pixelIndex = ((size_t)y * (size_t)xdots) + (size_t)x;
    if (pixelIndex < wpixels->size())
	(*wpixels)[pixelIndex] = (float)colour;
    }

