/*
    Plot.h - interface for the CPlot class.

    Written in Microsoft Visual C++ by Paul de Leeuw.
*/

#include <windows.h>
#include <vector>
#include <atomic>
#include "Dib.h"
#include "manpwin.h"
#include "colour.h"
#include "fractype.h"

// Plot types
#define	USEPALETTE  1
#define	USEWPIXELS  2

#define TESS_SPECIAL_COLOUR   -4L

#pragma once

/**************************************************************************
    Lighting parameters for glossy 3D spheres.

    Defaults reproduce the original glossy renderer.
**************************************************************************/

struct SphereLighting
    {
    double LightX = -0.45;
    double LightY = -0.55;
    double LightZ = 0.70356236397;

    double Ambient = 0.22;
    double Diffuse = 0.72;
    double Specular = 0.75;
    double Shininess = 48.0;
    };

class CPlot
    {
    public:
	CPlot();                              // default constructor
	CPlot(std::vector<float>& wp);        // explicit constructor
	void	GetRGB(DWORD colour, BYTE *rgb);
	void	GetRGB(DWORD colour, RGBTRIPLE *rgb);
	void	GetRGB(DWORD colour, RGBTRIPLE *rgb, BYTE *Palette);
	void    PlotPoint(WORD x, WORD y, DWORD colour);
	void	OutRGBpoint(WORD x, WORD y, RGBTRIPLE colour);
	DWORD   GetColour(WORD x, WORD y);
	DWORD	GetColour(WORD x, WORD y, BYTE &flags);
	void	OutputLine(WORD x0, WORD line, WORD length, DWORD *buffer);
	void	RefreshScreen(void);
	void	DisplayCircle(int centrex, int centrey, int radius, DWORD colour);
	void	DisplayFilledCircle(int centrex, int centrey, int radius, DWORD colour);
	int	Display3DCircle(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour);
	// Use default lighting.
	int	DisplayGlossy3DCircle(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour);
	// Use caller-supplied lighting.
	int	DisplayGlossy3DCircle(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour, const SphereLighting& lighting);
	// hexagonal plotting
	void	DisplayHexagon(int centrex, int centrey, int radius, DWORD colour);
	void	DisplayFilledHexagon(int centrex, int centrey, int radius, DWORD colour);
	int	Display3DHexagon(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour);
	int	DisplayGlossy3DHexagon(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour);
	int	DisplayGlossy3DHexagon(CDib *Dib3D, int centrex, int centrey, int radius, BYTE *colour, const SphereLighting& lighting);
	// Bubbles
	void	DisplayBubblePair(int x1, int y1, int r1, int x2, int y2, int r2, DWORD colour1, DWORD colour2, DWORD seamColour, double curvature);
	void	InitPlot(long thresholdIn, CTrueCol *TrueColIn, std::vector<float> *wpixelsIn, int xdotsIn, int ydotsIn, int widthIn, int heightIn, int bits_per_pixelIn, CDib *DibIn, int flagsIn);
	void	DoPlot(int x, int y, DWORD colour);
	void	FilterPoint(WORD x, WORD y, DWORD colour, RGBTRIPLE *FilterRGB);
	void	genline(int x0, int y0, int x1, int y1, DWORD col);

	int	flags = 0;

    private:
	bool	DebugValidate(const char* where) const;
	long	threshold;			// maximun iterations
	CTrueCol    *TrueCol;			// palette info
	std::vector<float>* wpixels = nullptr;
	int	xdots, ydots, height, width, bits_per_pixel;

	CDib	*Dib;				// Device Independent Bitmap

    };

