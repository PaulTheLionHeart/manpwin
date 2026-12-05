/*
   ParamAnim.cpp - a module for animating parameters
   Thanks to Marcus Rezende 

   Written in Microsoft Visual C++ by Paul de Leeuw.
*/

#include	<stdio.h>
#include	"manp.h"
#include	"Fract.h"
#include	"resource.h"
#include	"fractype.h"
#include	"fractalp.h"
#include	"BigDouble.h"
#include	"polygon.h"
#include	"colour.h"
#include	"colour.h"
#include	"OscProcess.h"
#include	"SafeStrings.h"

#define MAXPOINTS 16

extern	int	user_data(HWND);
extern	char	*GenerateMPEGFileName (char *, char *);
extern	char	*GenerateAnimFileName (char *, char *);
extern	void	SetUpFilename(char *Filename, char *Folder, char *AnimType);
extern	char	*AnimData(void);

extern	BOOL	WritePNGFrames;			// write frames to PNG files
extern	BOOL	WriteMemFrames;			// write frames to memory
extern	BOOL	WritePNGList;			// write PNG filenames to a *lst file
extern	BOOL	WriteMPEGFrames;		// write frames directly to an MPEG file

extern	char	MPGPath[];			// path for MPEG files
extern	char	MPGFile[];			// MPEG file
extern	char	PNGName[];			// base name for PNG file sequence
extern	char	ANIMPNGPath[];			// path for animated PNG files and LST files
extern	char	PNGFile[];			// PNG file
extern	char	ScriptFileName[];		// base name for script file 

extern	char	PNGName[];			// base name for PNG file sequence

static	double	xscale, yscale;
static	double	StartRate = -1.0, EndRate = 1.0;
static	char	StartRateStr[MAX_PATH];		// these are used because there may be very small differences if using higher precision
static	char	EndRateStr[MAX_PATH];

static	int	ParamNumber = 0;
static	int	frames = 100;

/**************************************************************************
    Determine whether the current fractal supports the common
    3D rotation, lighting and perspective structure.
**************************************************************************/

bool CManp::Supports3DTransformation(void)
    {
    switch (type)
	{
	case MENGER:
	    return true;

	default:
	    return false;
	}
    }

/**************************************************************************
	Parameter script generator
**************************************************************************/

int	CManp::GenParameterScript(HWND hwnd, char *filename, bool Anim3D)
    {
    int		i, k;
    char	s[120];
    FILE	*out;
    char	ascii[6];

    if ((out = fopen(filename, "w")) == NULL)
	{
	SAFE_SPRINTF(s, "Cannot open output file %s\nDoes Folder exist?", filename);
	MessageBox (hwnd, s, "Animation", MB_ICONEXCLAMATION | MB_OK);
	MessageBeep (0);
	return -1;
	}

    fprintf(out, "-t%ld -s\"%s\" %s", threshold, PNGName, AnimData());	// add quotes to filename to trap spaces in path
    if (BigNumFlag)
	{
	std::vector<char> s1(SIZEOF_BF_VARS);
	std::vector<char> s2(SIZEOF_BF_VARS);
	std::vector<char> s3(SIZEOF_BF_VARS);

	BigHor.ToString(s1.data(), (int)s1.size(), false);
	BigVert.ToString(s2.data(), (int)s2.size(), false);
	BigWidth.SafeSprintf(s3.data(), (int)s3.size(), "%.20Re");

	s1[decimals + 5] = '\0';     // no need to print too many decimals
	s2[decimals + 5] = '\0';
	s3[decimals + 5] = '\0';

	fprintf(out, " -c%s,%s,%s\n", s1.data(), s2.data(), s3.data());
	}
    else
	fprintf(out, " -c%.24f,%.24f,%.24g\n", gManp->hor, gManp->vert, gManp->mandel_width);
//	fprintf(out, " -c%24.24f,%24.24f,%24.24g\n", gManp->hor, gManp->vert, gManp->mandel_width);

    fprintf(out, "Parameter Animation: %10.10f %10.10f %d %d %d\n", StartRate, EndRate, frames, ParamNumber + (Anim3D ? 20 : 0), Return2Start);
    fprintf(out, "Palette=\n");
    for (i = 0, k = 0; i < threshold; i++, k++)
	{
	if (k == 20)							// group into lumps of 20
	    {
	    k = 0;
	    fprintf(out, "\n");
	    }
	ConvertRGB2ASCII(TrueCol.PalettePtr[i], ascii);
	fprintf(out, "%s", ascii);
	}
    fprintf(out, "\n");
    fclose(out);
    return 0;
    }

/**************************************************************************
	Dialog For Setting Up Parameter Animation
**************************************************************************/

INT_PTR CALLBACK ParamAnimDlg (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
     {
     char		*fileptr;
     HWND		hCtrl;
     BOOL		TempCheck;
     BOOL		bTrans ;
     char		s[MAXPARAM + 1][100];		// +1 to handle bailout
     static	char	TempFile[MAX_PATH];
     static	char	TempStr[MAX_PATH];
     static	struct	OscillatorSpecificStuff	*DatabasePtr; 
     int		i;
     static	int	NumParams;
     static	int	NumVariables;
     static	bool	Anim3D;

     switch (message)
	  {
	  case WM_INITDIALOG:
	        Anim3D = (lParam == 1);
		gManp->RebuildFractalMetadata(gManp->type, gManp->subtype);
		hCtrl = GetDlgItem (hDlg, IDC_SHOWPALETTE);
		SendMessage(hCtrl, BM_SETCHECK, gManp->TrueCol.ScriptPaletteFlag, 0L);
		hCtrl = GetDlgItem (hDlg, IDC_STARTNOW);
		SendMessage(hCtrl, BM_SETCHECK, gManp->StartImmediately, 0L);
		hCtrl = GetDlgItem (hDlg, IDC_RETURN);
		SendMessage(hCtrl, BM_SETCHECK, gManp->Return2Start, 0L);
		SAFE_SPRINTF(TempStr, "%.12f", StartRate);
		SetDlgItemText(hDlg, IDC_RATE_START, TempStr);
		SAFE_SPRINTF(TempStr, "%.12f", EndRate);
		SetDlgItemText(hDlg, IDC_RATE_END, TempStr);
		SetDlgItemInt(hDlg, IDC_PARAM_NUM, ParamNumber, TRUE);
		// The parameter animation dialogue supports two independent modes:
		//
		// Ordinary parameter animation:
		//     Display the fractal-specific parameters and variables.
		//     Values are stored in param[] or rqlim (Bailout).
		//
		// 3D parameter animation:
		//     Reuse the same dialogue controls for rotation, lighting,
		//     perspective and recursion depth.
		//     Values are accessed through Get3DAnimParam().
		//
		//     Dialogue parameters 0..10 map to script parameters 20..30.
		//     These are logical animation identifiers, NOT param[] indices.
		//
		// The two initialisation paths are mutually exclusive.
		if (Anim3D)
		    {
		    static const char *ParamNames[] =
			{
			"X Rotation",
			"Y Rotation",
			"Z Rotation",
			"Main Light Azimuth",
			"Main Light Elevation",
			"Ambient Intensity",
			"Diffuse Intensity",
			"Fill Light Azimuth",
			"Fill Light Intensity",
			"Perspective"
			};

		    SetWindowText(hDlg, "Select 3D Animation Parameters");

		    NumParams = 10;
		    NumVariables = 0;

		    for (i = 0; i < NumParams; i++)
			{
			SAFE_SPRINTF(s[i], "%g", *gManp->Get3DAnimParam(20 + i));
			SetDlgItemText(hDlg, ID_FRACPARTX1 + i, ParamNames[i]);
			SetDlgItemText(hDlg, ID_FRACPARAM1 + i, s[i]);
			}

		    SetDlgItemText(hDlg, IDC_ANIM_BAILOUT_LABEL, "Recursion Depth");
		    SAFE_SPRINTF(s[15], "%g", *gManp->Get3DAnimParam(30));
		    SetDlgItemText(hDlg, ID_FRACPARAM16, s[15]);
		    }
		else
		    {
		    // Ordinary parameter animation: select the appropriate parameter layout for the current fractal family.
		    switch (gManp->type)
			{
			// Oscillator-family layout:
			// param[0..9]   = formula constants
			// param[10..19] = state variables / dimensions
			// These are displayed as two separate groups of NUMPARAM controls.
			case OSCILLATORS:
			case FRACTALMAPS:
			case SPROTTMAPS:
			case SURFACES:
			case KNOTS:
			case CURVES:
			    DatabasePtr = gManp->OscProcess.LoadDatabasePointer(gManp->type, gManp->subtype);
			    if (gManp->type == OSCILLATORS)
				SetWindowText (hDlg, "Select Chaotic Oscillator Parameters");
			    else if (gManp->type == FRACTALMAPS)
				SetWindowText(hDlg, "Select Fractal Map Parameters");
			    else if (gManp->type == SPROTTMAPS)
				SetWindowText(hDlg, "Select Sprott Fractal Map Parameters");
			    else  if (gManp->type == SURFACES)
				SetWindowText (hDlg, "Select Surface Parameters");
			    else  if (gManp->type == KNOTS)
				SetWindowText (hDlg, "Select Knot Parameters");
			    else  if (gManp->type == CURVES)
				SetWindowText (hDlg, "Select Knot Parameters");

			    NumParams = DatabasePtr->numparams;
			    for (i = 0; i < NumParams && i < NUMPARAM; i++)
				{
				SAFE_SPRINTF(s[i], "%g", DatabasePtr->paramvalue[i]);
				SetDlgItemText(hDlg, ID_FRACPARTX1 + i, DatabasePtr->paramname[i]);
				SetDlgItemText(hDlg, ID_FRACPARAM1 + i, s[i]);
				}
			    for (i = NumParams; i < NUMPARAM; i++)
				SetDlgItemText(hDlg, ID_FRACPARTX1 + i, "     N/A");
			    NumVariables = DatabasePtr->numvariables;
			    for (i = 0; i < NumVariables && i < NUMPARAM; i++)
				{
				SAFE_SPRINTF(s[i], "%f", DatabasePtr->variablevalue[i]);
				SetDlgItemText(hDlg, ID_FRACVARTX01 + i, DatabasePtr->variablename[i]);
				SetDlgItemText(hDlg, ID_FRACVAR01 + i, s[i]);
				}
			    for (i = NumVariables; i < NUMPARAM; i++)
				SetDlgItemText(hDlg, ID_FRACVARTX01 + i, "     N/A");
			    break;
			    // IMPORTANT:
			    // ID_FRACPARAM16 is used as the physical edit control for the Bailout
			    // pseudo-parameter in the parameter-animation dialog.
			    //
			    // This does NOT correspond to gManp->param[15].
			    // gManp->param[15] is reserved for PrePaletteColour.
			    //
			    // Logical animation numbering:
			    //   Ordinary Pixel fractals: ParamNumber 10 = Bailout
			    //   Perturbation/Slope:      ParamNumber 15 = Bailout
			    //
			    // The actual bailout value is stored in gManp->rqlim.
			case SLOPEFORWARDDIFF:
			case SLOPEDERIVATIVE:
			case PERTURBATION:
			    if (gManp->type == SLOPEFORWARDDIFF || gManp->type == SLOPEDERIVATIVE || gManp->type == PERTURBATION)
				{
				if (gManp->type == SLOPEFORWARDDIFF)
				    NumParams = SlopeFwdDiffSpecific[gManp->subtype].numparams;
				else if (gManp->type == SLOPEDERIVATIVE)
				    NumParams = SlopeDerivSpecific[gManp->subtype].numparams;
				else if (gManp->type == PERTURBATION)
				    NumParams = PerturbationSpecific[gManp->subtype].numparams;
				for (i = 0; i < NumParams && i < NUMSLOPEPARAM - 1; i++)	// NUMSLOPEPARAM  - 1 because param[15] is reserved for start colour
				    {
				    SAFE_SPRINTF(s[i], "%g", *gManp->Fractal.ParamValue[i]);
				    SetDlgItemText(hDlg, ID_FRACPARTX1 + i, gManp->Fractal.ParamName[i]);
				    SetDlgItemText(hDlg, ID_FRACPARAM1 + i, s[i]);
				    }
				for (i = NumParams; i < NUMSLOPEPARAM - 1; i++)	// NUMSLOPEPARAM  - 1 because param[15] is reserved for start colour
				    SetDlgItemText(hDlg, ID_FRACPARTX1 + i, "     N/A");
				SAFE_SPRINTF(s[15], "%f", gManp->rqlim);
				SetDlgItemText(hDlg, ID_FRACPARAM16, s[15]);
				}
			    break;
			default:
			    NumParams = gManp->Fractal.NumParam;
			    for (i = 0; i < NumParams && i < NUMPARAM; i++)
				{
				SAFE_SPRINTF(s[i], "%g", *gManp->Fractal.ParamValue[i]);
				SetDlgItemText(hDlg, ID_FRACPARTX1 + i, gManp->Fractal.ParamName[i]);
				SetDlgItemText(hDlg, ID_FRACPARAM1 + i, s[i]);
				}
			    for (i = NumParams; i < NUMPARAM; i++)
				SetDlgItemText(hDlg, ID_FRACPARTX1 + i, "     N/A");
			    SAFE_SPRINTF(s[15], "%f", gManp->rqlim);
			    SetDlgItemText(hDlg, ID_FRACPARAM16, s[15]);
			    break;
			}
		    }

		SetUpFilename(ScriptFileName, "sci", "Param");
		SetUpFilename(PNGName, "animpng", "Param");
		SetDlgItemText(hDlg, IDC_SCRIPT_FILENAME, ScriptFileName);
		SetDlgItemText(hDlg, IDC_SEQUENCE_NAME, PNGName);
		hCtrl = GetDlgItem (hDlg, IDC_WRITEPNGDIRECT);
		SendMessage(hCtrl, BM_SETCHECK, WritePNGFrames, 0L);
		hCtrl = GetDlgItem (hDlg, IDC_WRITEMPEGDIRECT);
		SendMessage(hCtrl, BM_SETCHECK, WriteMPEGFrames, 0L);
		hCtrl = GetDlgItem (hDlg, IDC_WRITEMEMDIRECT);
		SendMessage(hCtrl, BM_SETCHECK, WriteMemFrames, 0L);
		hCtrl = GetDlgItem (hDlg, IDC_WRITEPNGFILELIST);
		SendMessage(hCtrl, BM_SETCHECK, WritePNGList, 0L);
		SetDlgItemInt(hDlg, IDC_FRAMES, frames, TRUE);
	        return TRUE ;

	  case WM_COMMAND:
	        switch ((int) LOWORD(wParam))
		    {
		    case IDC_WRITEMPEGDIRECT:
			hCtrl = GetDlgItem (hDlg, IDC_WRITEMPEGDIRECT);
			WriteMPEGFrames = (BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);
			if (WriteMPEGFrames)					// no point in writing other forms if direct to MPEG
			    {
			    hCtrl = GetDlgItem (hDlg, IDC_WRITEPNGDIRECT);
			    SendMessage(hCtrl, BM_SETCHECK, FALSE, 0L);
			    hCtrl = GetDlgItem (hDlg, IDC_WRITEMEMDIRECT);
			    SendMessage(hCtrl, BM_SETCHECK, FALSE, 0L);
			    hCtrl = GetDlgItem (hDlg, IDC_WRITEPNGFILELIST);
			    SendMessage(hCtrl, BM_SETCHECK, FALSE, 0L);
			    WritePNGFrames = WriteMemFrames = WritePNGList = FALSE;
			    _snprintf_s(MPGFile, _MAX_PATH, _TRUNCATE, "%s", GenerateAnimFileName (MPGPath, PNGName));
			    SetDlgItemText(hDlg, IDC_SEQUENCE_NAME, MPGFile);
			    }
			return TRUE;

		    case IDC_WRITEPNGDIRECT:
		    case IDC_WRITEMEMDIRECT:
		    case IDC_WRITEPNGFILELIST:
			hCtrl = GetDlgItem (hDlg, (int) LOWORD(wParam));
			TempCheck = (BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);
			if (TempCheck)						// see above
			    {
			    hCtrl = GetDlgItem (hDlg, IDC_WRITEMPEGDIRECT);
			    SendMessage(hCtrl, BM_SETCHECK, FALSE, 0L);
			    WriteMPEGFrames = FALSE;
			    }
//			_snprintf_s(PNGFile, _MAX_PATH, _TRUNCATE, "%s", GenerateAnimFileName (ANIMPNGPath, PNGName));
//			SetDlgItemText(hDlg, IDC_SEQUENCE_NAME, PNGFile);
			return TRUE;

		    case IDOK:
			GetDlgItemText(hDlg, IDC_SEQUENCE_NAME, PNGName, MAX_PATH);
			fileptr = PNGName + strlen(PNGName);
			while (fileptr > PNGName && *fileptr != '.')
			    fileptr--;	
			if (*fileptr == '.')						// remove any extension
			    *fileptr = '\0';
			
			if (WriteMPEGFrames)						// generate MPEG filename
			    {
			    GetDlgItemText(hDlg, IDC_SEQUENCE_NAME, TempFile, MAX_PATH);
			    _snprintf_s(MPGFile, _MAX_PATH, _TRUNCATE, "%s", GenerateMPEGFileName (MPGPath, TempFile));
			    }

			GetDlgItemText(hDlg, IDC_SCRIPT_FILENAME, ScriptFileName, 400);
			fileptr = ScriptFileName + strlen(ScriptFileName);
			while (fileptr > ScriptFileName && *fileptr != '.')
			    fileptr--;							// remove extension
			if (*fileptr == '.')
			    *fileptr = '\0';
			strcat_s(ScriptFileName, MAX_PATH, ".sci");
			hCtrl = GetDlgItem (hDlg, IDC_STARTNOW);
			gManp->StartImmediately = (BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);
			hCtrl = GetDlgItem (hDlg, IDC_RETURN);
			gManp->Return2Start = (BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);
			hCtrl = GetDlgItem (hDlg, IDC_SHOWPALETTE);
			gManp->TrueCol.ScriptPaletteFlag = (BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);
			GetDlgItemText(hDlg, IDC_RATE_START, StartRateStr, MAX_PATH);
			sscanf(StartRateStr, "%lf", &StartRate);
			GetDlgItemText(hDlg, IDC_RATE_END, EndRateStr, MAX_PATH);
			sscanf(EndRateStr, "%lf", &EndRate);

			if (Anim3D)
			    {
			    for (i = 0; i < 10; i++)
				{
				GetDlgItemText(hDlg, ID_FRACPARAM1 + i, s[i], 100);
				*gManp->Get3DAnimParam(20 + i) = atof(s[i]);
				}

			    GetDlgItemText(hDlg, ID_FRACPARAM16, s[15], 100);
			    *gManp->Get3DAnimParam(30) = atof(s[15]);

			    gManp->Using3DandLighting = true;
			    }
			else
			    {
			    // Entire existing MaxEditableParams, parameter,
			    // bailout and oscillator variable processing block.
			    int MaxEditableParams;

			    if (gManp->type == SLOPEFORWARDDIFF || gManp->type == SLOPEDERIVATIVE || gManp->type == PERTURBATION)
				MaxEditableParams = NUMSLOPEPARAM - 1;			// param[15] is reserved for start colour
			    else
				MaxEditableParams = NUMPARAM;

			    for (i = 0; i < NumParams && i < MaxEditableParams; i++)	// pick up any changes to the initial parameter values
				{
				GetDlgItemText(hDlg, ID_FRACPARAM1 + i, s[i], 100);
				gManp->param[i] = atof(s[i]);
				}

			    // Bailout pseudo-parameter.  s[15] is only a text buffer for
			    // ID_FRACPARAM16; it is unrelated to gManp->param[15].
			    GetDlgItemText(hDlg, ID_FRACPARAM16, s[15], 100);
			    gManp->rqlim = atof(s[15]);
			    if (gManp->type == OSCILLATORS || gManp->type == FRACTALMAPS || gManp->type == SPROTTMAPS || gManp->type == SURFACES || gManp->type == KNOTS || gManp->type == CURVES)
				{
				for (i = 0; i < NumVariables && i < NUMPARAM; i++)	// pick up any changes to the initial variable values
				    {
				    GetDlgItemText(hDlg, ID_FRACVAR01 + i, s[i], 100);
				    gManp->param[i + NUMPARAM] = atof(s[i]);
				    }
				}
			    }
			ParamNumber = GetDlgItemInt(hDlg, IDC_PARAM_NUM, &bTrans, TRUE);

			if (Anim3D)
			    {
			    if (ParamNumber < 0 || ParamNumber > 10)
				ParamNumber = 0;
			    }
			else if (gManp->type == SLOPEFORWARDDIFF || gManp->type == SLOPEDERIVATIVE || gManp->type == PERTURBATION)
			    {
			    // Parameters 0..14 are real parameters.
			    // Parameter 15 is the Bailout pseudo-parameter.
			    if (ParamNumber < 0 || ParamNumber >= NUMSLOPEPARAM)
				ParamNumber = 0;
			    }
			else if (gManp->type == OSCILLATORS || gManp->type == FRACTALMAPS || gManp->type == SPROTTMAPS || gManp->type == SURFACES || gManp->type == KNOTS || gManp->type == CURVES)
			    {
			    // These families use two genuine groups:
			    //   0..9   constants
			    //   10..19 variables
			    // They do not use a Bailout pseudo-parameter.
			    if (ParamNumber < 0 || ParamNumber >= 2 * NUMPARAM)
				ParamNumber = 0;
			    }
			else
			    {
			    // Ordinary Pixel-style fractals use parameters 0..9.
			    // Parameter 10 is the Bailout pseudo-parameter.
			    if (ParamNumber < 0 || ParamNumber > NUMPARAM)
				ParamNumber = 0;
			    }

			hCtrl = GetDlgItem (hDlg, IDC_WRITEPNGDIRECT);
			WritePNGFrames = (BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);
			hCtrl = GetDlgItem (hDlg, IDC_WRITEMEMDIRECT);
			WriteMemFrames = (BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);
			hCtrl = GetDlgItem (hDlg, IDC_WRITEMPEGDIRECT);
			WriteMPEGFrames = (BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);
			hCtrl = GetDlgItem (hDlg, IDC_WRITEPNGFILELIST);
			WritePNGList = (BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);
			frames = GetDlgItemInt(hDlg, IDC_FRAMES, &bTrans, TRUE);
			if (frames <= 0)
			    frames = 20;
			if (frames > MAXANIM)
			    frames = MAXANIM;
			gManp->GenParameterScript(hDlg, ScriptFileName, Anim3D);
			EndDialog (hDlg, TRUE);
			return TRUE;

		    case IDCANCEL:
			EndDialog (hDlg, FALSE);
			return FALSE;
		   }
		   break;
	    }
      return FALSE ;
      }

