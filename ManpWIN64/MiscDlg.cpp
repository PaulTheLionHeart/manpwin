/*
   MISCDLG.CPP - a module for Fractals that are not bitmapped

   Written in Microsoft Visual C++ by Paul de Leeuw.
*/

#include <windowsx.h>
#include "OtherFunctions.h"
#include "resource.h"
#include "SafeStrings.h"
#include "Hailstone.h"
#include "Manp.h"
#include "Preview.h"
#include "Matrix.h"
#include <cmath>

extern	char	*InitCond[];		// initial conditions for direct formula parsing 
extern	char	*DirectFormula[];	// formulae for direct formula parsing 
extern	int	FindInitCond(char *Str);
extern	int	FindFormula(char *Str);

/**************************************************************************
	Dialog Control for Plasma Type
**************************************************************************/

INT_PTR CALLBACK PlasmaDlg (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
     {
     static	HANDLE	hCursor;
     char		s[100];
//     BOOL		bTrans ;
     static	UINT	tempPoints; 
     static     char	temp[20];
//     static     char	temp;
     static     UINT	tempParam;

     switch (message)
	  {
	  case WM_INITDIALOG:
	      SAFE_SPRINTF(s, "%2.2f", gManp->param[0]);
		SetDlgItemText(hDlg, IDC_PLASMA_GRAIN, s);
	        return TRUE ;

	  case WM_COMMAND:
	        switch ((int) LOWORD(wParam))
//	        switch (wParam)
		    {
		    case IDC_PLASMA_GRAIN:
			GetDlgItemText(hDlg, IDC_PLASMA_GRAIN, temp, 20);
		        return TRUE ;

		    case IDOK:
			sscanf(temp, "%lf", &gManp->param[0]);
			if (gManp->param[0] < 0.1 || gManp->param[0] > 50.0)
			    gManp->param[0] = 2.0;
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

/**************************************************************************
	Dialog Control for FrothyBasin Type
**************************************************************************/

INT_PTR CALLBACK FrothDlg (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
     {
//     HWND		hCtrl ;
     static	HANDLE	hCursor;
//     short		nCtrlID, filterSum, i, divisor; 
     BOOL		bTrans ;
     static	UINT	tempShading; 
     static     UINT	tempAttractors;
     static     UINT	tempParam;

     switch (message)
	  {
	  case WM_INITDIALOG:
		SetDlgItemInt(hDlg, IDC_3_OR_6, (int)gManp->param[0], TRUE);
		SetDlgItemInt(hDlg, IDC_SHADING, (int)gManp->param[1], TRUE);
	        return TRUE ;

	  case WM_COMMAND:
	        switch ((int) LOWORD(wParam))
//	        switch (wParam)
		    {
		    case IDC_3_OR_6:
			tempAttractors = GetDlgItemInt(hDlg, IDC_3_OR_6, &bTrans, TRUE);
		        return TRUE ;

		    case IDC_SHADING:
			tempShading = GetDlgItemInt(hDlg, IDC_SHADING, &bTrans, TRUE);
		        return TRUE ;

		    case IDOK:
			gManp->param[0] = (double)tempAttractors;
			if (gManp->param[0] != 6.0)		// only 3 or 6 allowed
			    gManp->param[0] = 3.0;
			gManp->param[1] = (double)tempShading;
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

/**************************************************************************
	Dialog Control for Cellular Automata Type
**************************************************************************/

INT_PTR CALLBACK CellularDlg (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
     {
//     HWND		hCtrl ;
     static	HANDLE	hCursor;
//     short		nCtrlID, filterSum, i, divisor; 
     char		s[100];
     BOOL		bTrans ;
     static	UINT	tempInit; 
     static     char	temp[20];
     static     UINT	tempType;
     static     UINT	tempStart;
     static     UINT	tempParam;

     switch (message)
	  {
	  case WM_INITDIALOG:
		SAFE_SPRINTF(s, "%2.0f", gManp->param[1]);
		SetDlgItemText(hDlg, IDC_CELL_RULE, s);
		SetDlgItemInt(hDlg, IDC_INIT_STRING, (int)gManp->param[0], TRUE);
		SetDlgItemInt(hDlg, IDC_CELL_TYPE, (int)gManp->param[2], TRUE);
		SetDlgItemInt(hDlg, IDC_START_ROW, (int)gManp->param[3], TRUE);
	        return TRUE ;

	  case WM_COMMAND:
	        switch ((int) LOWORD(wParam))
//	        switch (wParam)
		    {
		    case IDC_CELL_RULE:
			GetDlgItemText(hDlg, IDC_CELL_RULE, temp, 20);
		        return TRUE ;

		    case IDC_INIT_STRING:
			tempInit = GetDlgItemInt(hDlg, IDC_INIT_STRING, &bTrans, TRUE);
		        return TRUE ;

		    case IDC_START_ROW:
			tempStart = GetDlgItemInt(hDlg, IDC_START_ROW, &bTrans, TRUE);
		        return TRUE ;

		    case IDC_CELL_TYPE:
			tempType = GetDlgItemInt(hDlg, IDC_CELL_TYPE, &bTrans, TRUE);
		        return TRUE ;

		    case IDOK:
			sscanf(temp, "%lf", &gManp->param[1]);
			gManp->param[0] = (double)tempInit;
			gManp->param[2] = (double)tempType;
			gManp->param[3] = (double)tempStart;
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

/**************************************************************************
	Dialog Control for Walk Type
**************************************************************************/

INT_PTR CALLBACK WalkDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
    //     static	HANDLE	hCursor;
    char		s[100];
    //     BOOL		bTrans ;
    static	UINT	tempPoints;
    static     char	temp[20];
    //     static     char	temp;
    static     UINT	tempParam;

    switch (message)
	{
	case WM_INITDIALOG:
	    SAFE_SPRINTF(s, "%3.2f", gManp->param[0]);
	    SetDlgItemText(hDlg, IDC_WALK_STEPSIZE, s);
	    return TRUE;

	case WM_COMMAND:
	    switch ((int)LOWORD(wParam))
		//	        switch (wParam)
		{
		case IDC_WALK_STEPSIZE:
		    GetDlgItemText(hDlg, IDC_WALK_STEPSIZE, temp, 20);
		    return TRUE;

		case IDOK:
		    sscanf(temp, "%lf", &gManp->param[0]);
		    if (gManp->param[0] != 999.0)
			if (gManp->param[0] < 0.1 || gManp->param[0] > 100.0)
			    gManp->param[0] = 1.0;
		    EndDialog(hDlg, TRUE);
		    return TRUE;

		case IDCANCEL:
		    EndDialog(hDlg, FALSE);
		    return FALSE;
		}
	    break;
	}
    return FALSE;
    }

/**************************************************************************
	Dialog Box for loading functions
**************************************************************************/

INT_PTR CALLBACK LyapDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
    int i, j;
    static	int	index1 = -1, index2 = -1;
    static	int	numtrig;
    char		s[NUMPARAM][100];
    char		Bailout[120];
    CTrigFn		TrigFn;

    switch (message) 
	{
        case WM_INITDIALOG:
	    SAFE_SPRINTF(Bailout, "%14.14lf", gManp->rqlim);
	    SetDlgItemText(hDlg, IDC_BAILOUT, Bailout);
//            SetDlgItemText(hDlg, ID_FRACNAME, 	fractalspecific[type].name);
            for (j = 0; j < gManp->Fractal.NumParam; j++)
		{
		SAFE_SPRINTF(s[j], "%f", *gManp->Fractal.ParamValue[j]);
		SetDlgItemText(hDlg, ID_FRACPARTX1 + j, gManp->Fractal.ParamName[j]);
		SetDlgItemText(hDlg, ID_FRACPARAM1 + j, s[j]);
		}
            for (i = gManp->Fractal.NumFunct + gManp->Fractal.NumParam; i < NUMPARAM; i++)
		SetDlgItemText(hDlg, ID_FRACPARTX1 + i, "     N/A");
	    SetDlgItemText(hDlg, IDC_LYAPSEQ, gManp->LyapSequence);	// we cheat and use Fractal.Fn1 to store the Lyapunov sequence
	    return ( TRUE);

        case WM_COMMAND:
	    switch ((int) LOWORD(wParam))
//	    switch (wParam)
		{
                case IDOK:
		    GetDlgItemText(hDlg, IDC_BAILOUT, Bailout, 100);
		    gManp->rqlim = atof(Bailout);
		    for (j = 0; j < gManp->Fractal.NumParam; j++)
			{
			GetDlgItemText(hDlg, ID_FRACPARAM1 + j, s[j], 100);
			*gManp->Fractal.ParamValue[j] = atof(s[j]);
			}
		    GetDlgItemText(hDlg, IDC_LYAPSEQ, gManp->LyapSequence, 100);	// we cheat and use Fractal.Fn1 to store the Lyapunov sequence
		    EndDialog(hDlg, TRUE);
                    return ( TRUE);
                  
                case IDCANCEL:
                    EndDialog(hDlg, FALSE);
                    return (FALSE);
                    
//		    return ( TRUE);
	    return ( TRUE);
	    }
	}
    return (FALSE);
    }

/**************************************************************************
	Dialog Box for screen formulae
**************************************************************************/

extern	char	*str_find_ci(char *, char *);

void	AnalyseFormulaString(char *Startup, char *OrigStartup, char *Formula, char *Bailout, char *FormulaString)

    {
    char    *s, *t, *u;

    std::vector<char> TempStr(strlen(FormulaString) + 1);
    strcpy_s(TempStr.data(), TempStr.size(), FormulaString);
    char* p = TempStr.data();
    u = str_find_ci(TempStr.data(), ";");		// is it a comment?

    if (u)
	*u = '\0';					// remove comment
    s = str_find_ci(TempStr.data(), ":");			// possible initial condition
    if (s)						// initial condition is given in the string and it's not part of a comment
	{
	*(s - 1) = '\0';				// replace the ':' with a NULL
	strcpy(Startup, p);
	p = s;
	}
    else 
	strcpy(Startup, OrigStartup);

    if ((t = str_find_ci(p, "|")) != 0)			// bailout is given in the string
	{ 
	*(t - 2) = '\0';				// t - 2 so we keep the '|'
	strcpy(Formula, p);
	p = t - 1;
	strcpy(Bailout, p);
	}
    else
	{
	strcpy(Formula, p);
	strcpy(Bailout, "|z| < 4.0");
	}
    }

void	CreateFormulaString(char *Startup, char *Formula, char *Bailout, char *FormulaString)

    {
    char    *p, *q;
    char    temp[MAXFORMULASTRINGLENGTH];

    SAFE_SPRINTF(temp, "%s:%s,%s", Startup, Formula, Bailout);
    p = temp;
    q = FormulaString;

    while (*p)
	{
	if (*p == '\n')
	    {
	    *q = ',';
	    p++; q++;
	    }
	else if(*p == '\r')
	    p++;			// remove linefeeds
	else
	    { 
	    *q = *p; 
	    p++; q++;
	    }
	}
    *q = '\0';
    }

/**************************************************************************
    Get Initial conditions
**************************************************************************/

int FindInitCond(char *Str)
    {
    int		n;
    size_t	size;

    size = strlen(Str);
    for (n = 0; InitCond[n]; n++)
	{
	if (!strnicmp(InitCond[n], Str, size))
	    return n;
	}
    return -1;			// not found
    }

/**************************************************************************
    Get Screen Parser Formulae
**************************************************************************/

int FindFormula(char *Str)
    {
    int		n;
    size_t	size;

    size = strlen(Str);
    for (n = 0; DirectFormula[n]; n++)
	{
	if (!strnicmp(DirectFormula[n], Str, size))
	    return n;
	}
    return -1;			// not found
    }

INT_PTR CALLBACK ScrnFormDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)

    {
    int			i;
    static	int	index = -1;
    static	int	index1 = -1;
    static	char	Formula[1200] = "z = z*z + c + p1";
    static	char	Bailout[120] = "|z| < 4.0";
    static	char	Startup[1200] = "z=c=pixel";
    static	int	OldIndex1;				// used to check if formula has been edited. If it doesn't change, then it is either a repeat or a change in the current formula

    switch (message) 
	{
        case WM_INITDIALOG:
	    for (i = 0; InitCond[i]; i++)
		SendDlgItemMessage(hDlg, IDC_INITIAL, LB_ADDSTRING, (WPARAM)NULL, (LPARAM) (LPSTR) InitCond[i]);
	    if (index == -1 || *Startup != '\0')		// index not loaded, but have a default
		index = FindInitCond(Startup);
	    for (i = 0; DirectFormula[i]; i++)
		SendDlgItemMessage(hDlg, IDC_FORMULA, LB_ADDSTRING, (WPARAM)NULL, (LPARAM) (LPSTR) DirectFormula[i]);
	    if (index1 == -1 || *Formula != '\0')		// index not loaded, but have a default
		if (OldIndex1 != index1)			// it won't be found if the formula has been edited
		    index1 = FindFormula(Formula);
	    if (*gManp->FormulaString == '\0')				// allow the user to choose one of the formulae from the list
		OldIndex1 = index1;
	    else						// if we already hgave a formula loaded, then we present this to the user
		{
		AnalyseFormulaString(Startup, "", Formula, Bailout, gManp->FormulaString);
		OldIndex1 = index1 = -1;
		}
	    SetDlgItemText(hDlg, IDC_BAILOUT, Bailout);
	    SetDlgItemText(hDlg, IDC_FORMULAVALUE, Formula);
	    SetDlgItemText(hDlg, IDC_INITIALVALUE, Startup);
	    return ( TRUE);

        case WM_COMMAND:
	    switch ((int) LOWORD(wParam))
//	    switch (wParam)
		{
                case IDOK:
		    GetDlgItemText(hDlg, IDC_FORMULAVALUE, Formula, 1200);
		    GetDlgItemText(hDlg, IDC_BAILOUT, Bailout, 100);
		    GetDlgItemText(hDlg, IDC_INITIALVALUE, Startup, 1200);
		    CreateFormulaString(Startup, Formula, Bailout, gManp->FormulaString);
		    EndDialog(hDlg, TRUE);
                    return ( TRUE);
                  
                case IDCANCEL:
                    EndDialog(hDlg, FALSE);
                    return (FALSE);

                case IDC_FORMULA:
		    index1 = (int)SendDlgItemMessage(hDlg, IDC_FORMULA, LB_GETCURSEL, 0, 0L);
		    if (index1 == LB_ERR) 
			{
			index1 = 0;
			break;
			}
		    index = (int)SendDlgItemMessage(hDlg, IDC_INITIAL, LB_GETCURSEL, 0, 0L);
		    if (index < 0) index = 1;
		    if (*DirectFormula[index1] != '\0')
			if (OldIndex1 != index1)			// don't overwrite an edited formula
			    AnalyseFormulaString(Startup, InitCond[index], Formula, Bailout, DirectFormula[index1]);
		    SetDlgItemText(hDlg, IDC_BAILOUT, Bailout);
		    SetDlgItemText(hDlg, IDC_FORMULAVALUE, Formula);
		    SetDlgItemText(hDlg, IDC_INITIALVALUE, Startup);
		    return ( TRUE);
                case IDC_INITIAL:
		    index = (int)SendDlgItemMessage(hDlg, IDC_INITIAL, LB_GETCURSEL, 0, 0L);
		    if (index == LB_ERR) 
			{
			index1 = 0;
			break;
			}
		    SetDlgItemText(hDlg, IDC_INITIALVALUE, InitCond[index]);
		    strcpy(Startup, InitCond[index]);
//		    return ( TRUE);
	    return ( TRUE);
	    }
	}
    return (FALSE);
    }

/**************************************************************************
    Dialog Control for Triangles
**************************************************************************/

INT_PTR CALLBACK NumTriangleDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
    static     char	temp;
    static     UINT	tempParam;
    static     WORD	temp_special;
    BOOL		bTrans;
    //     char		s[24];

    switch (message)
	{
	case WM_INITDIALOG:
	    temp = gManp->subtype;
	    switch (gManp->subtype)
		{
		case 'A':
		    tempParam = IDC_A;
		    break;
		case 'B':
		    tempParam = IDC_B;
		    break;
		case 'C':
		    tempParam = IDC_C;
		    break;
		case 'D':
		    tempParam = IDC_D;
		    break;
		case 'E':
		    tempParam = IDC_E;
		    break;
		case 'F':
		    tempParam = IDC_F;
		    break;
		case 'G':
		    tempParam = IDC_G;
		    break;
		case 'H':
		    tempParam = IDC_H;
		    break;
		case 'I':
		    tempParam = IDC_I;
		    break;
		case 'J':
		    tempParam = IDC_J;
		    break;
		default:				// uninitialised
		    tempParam = IDC_A;
		    temp = 'A';
		    break;
		}

	    CheckRadioButton(hDlg, IDC_A, IDC_J, tempParam);
	    SetDlgItemInt(hDlg, IDC_PARAM1, 100, TRUE);
	    SetDlgItemInt(hDlg, IDC_PARAM2, 11, TRUE);
	    SetDlgItemInt(hDlg, IDC_PARAM3, 4, TRUE);
	    SetDlgItemInt(hDlg, IDC_PARAM4, 160, TRUE);
	    SetDlgItemInt(hDlg, IDC_PARAM5, 8, TRUE);
	    SetFocus(GetDlgItem(hDlg, tempParam));
	    return FALSE;

	case WM_COMMAND:
	    switch ((int)LOWORD(wParam))
		{
		case IDC_A:
		case IDC_B:
		case IDC_C:
		case IDC_D:
		case IDC_E:
		case IDC_F:
		case IDC_G:
		case IDC_H:
		case IDC_I:
		case IDC_J:
		    switch ((int)LOWORD(wParam))
			{
			case IDC_A:
			    temp = 'A';
			    break;
			case IDC_B:
			    temp = 'B';
			    break;
			case IDC_C:
			    temp = 'C';
			    break;
			case IDC_D:
			    temp = 'D';
			    break;
			case IDC_E:
			    temp = 'E';
			    break;
			case IDC_F:
			    temp = 'F';
			    break;
			case IDC_G:
			    temp = 'G';
			    break;
			case IDC_H:
			    temp = 'H';
			    break;
			case IDC_I:
			    temp = 'I';
			    break;
			case IDC_J:
			    temp = 'J';
			    break;
			}

		    CheckRadioButton(hDlg, IDC_A, IDC_J, (int)LOWORD(wParam));
		    return TRUE;

		case IDOK:
		    gManp->OthFn.GetNumberIterations(GetDlgItemInt(hDlg, IDC_PARAM1, &bTrans, TRUE));
		    gManp->OthFn.Getmoda(GetDlgItemInt(hDlg, IDC_PARAM2, &bTrans, TRUE));
		    gManp->OthFn.Getlo(GetDlgItemInt(hDlg, IDC_PARAM3, &bTrans, TRUE));
		    gManp->OthFn.Gethi(GetDlgItemInt(hDlg, IDC_PARAM4, &bTrans, TRUE));
		    gManp->OthFn.GetCircleSize(GetDlgItemInt(hDlg, IDC_PARAM5, &bTrans, TRUE));
		    gManp->subtype = temp;
		    EndDialog(hDlg, TRUE);
		    return TRUE;

		case IDCANCEL:
		    EndDialog(hDlg, FALSE);
		    return FALSE;
		}
	    break;
	}
    return FALSE;
    }

/*---------------------------------------------------------------------
	Circle Fractal Type dialogue box
  -------------------------------------------------------------------*/

INT_PTR CALLBACK CircleDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
    static     char	temp;
    static     UINT	tempParam, tempParam1;
    static     WORD	temp_special;
    HWND		hCtrl;
    BOOL		bTrans;
    int			FilledCircle;
    //     char		s[24];

    switch (message)
	{
	case WM_INITDIALOG:
	    temp = gManp->subtype;
	    switch (gManp->subtype)
		{
		case 'A':
		    tempParam = IDC_A;
		    break;
		case 'B':
		    tempParam = IDC_B;
		    break;
		case 'C':
		    tempParam = IDC_C;
		    break;
		case 'D':
		    tempParam = IDC_D;
		    break;
		case 'E':
		    tempParam = IDC_E;
		    break;
		case 'F':
		    tempParam = IDC_F;
		    break;
		case 'G':
		    tempParam = IDC_G;
		    break;
		case 'H':
		    tempParam = IDC_H;
		    break;
		case 'I':
		    tempParam = IDC_I;
		    break;
		case 'J':
		    tempParam = IDC_J;
		    break;
		case 'K':
		    tempParam = IDC_K;
		    break;
		case 'L':
		    tempParam = IDC_L;
		    break;
		case 'M':
		    tempParam = IDC_M;
		    break;
		    /*
					case 'N':
					    tempParam = IDC_N;
					    break;
					case 'O':
					    tempParam = IDC_O;
					    break;
					case 'P':
					    tempParam = IDC_P;
					    break;
					case 'Q':
					    tempParam = IDC_Q;
					    break;
					case 'R':
					    tempParam = IDC_R;
					    break;
					case 'S':
					    tempParam = IDC_S;
					    break;
					case 'T':
					    tempParam = IDC_T;
					    break;
		    */
		default:				// uninitialised
		    tempParam = IDC_A;
		    temp = 'A';
		    break;
		}
	    CheckRadioButton(hDlg, IDC_A, IDC_M, tempParam);
	    SetDlgItemInt(hDlg, IDC_PARAM1, (int)10, TRUE);
	    hCtrl = GetDlgItem(hDlg, IDC_DEFAULTPALETTE);
	    SendMessage(hCtrl, BM_SETCHECK, TRUE, 0L);
	    /*
			    switch (OthFn.FilledCircle)
				{
				case 1:
				    tempParam1 = IDC_FILLED;
				    break;
				case 2:
				    tempParam1 = IDC_UNFILLED;
				    break;
				case 3:
				    tempParam1 = IDC_3D;
				    break;
				}
	    */
	    gManp->OthFn.GetFilledCircle(3);
	    tempParam1 = IDC_3D;
	    CheckRadioButton(hDlg, IDC_FILLED, IDC_3D, tempParam1);
	    //		SetFocus(GetDlgItem(hDlg, tempParam));
	    return TRUE;

	case WM_COMMAND:
	    switch ((int)LOWORD(wParam))
		{
		case IDC_A:
		case IDC_B:
		case IDC_C:
		case IDC_D:
		case IDC_E:
		case IDC_F:
		case IDC_G:
		case IDC_H:
		case IDC_I:
		case IDC_J:
		case IDC_K:
		case IDC_L:
		case IDC_M:
		case IDC_N:
		case IDC_O:
		case IDC_P:
		case IDC_Q:
		case IDC_R:
		case IDC_S:
		case IDC_T:
		    switch ((int)LOWORD(wParam))
			{
			case IDC_A:
			    temp = 'A';
			    break;
			case IDC_B:
			    temp = 'B';
			    break;
			case IDC_C:
			    temp = 'C';
			    break;
			case IDC_D:
			    temp = 'D';
			    break;
			case IDC_E:
			    temp = 'E';
			    break;
			case IDC_F:
			    temp = 'F';
			    break;
			case IDC_G:
			    temp = 'G';
			    break;
			case IDC_H:
			    temp = 'H';
			    break;
			case IDC_I:
			    temp = 'I';
			    break;
			case IDC_J:
			    temp = 'J';
			    break;
			case IDC_K:
			    temp = 'K';
			    break;
			case IDC_L:
			    temp = 'L';
			    break;
			case IDC_M:
			    temp = 'M';
			    break;
			    /*
							case IDC_N:
							    temp = 'N';
							    break;
							case IDC_O:
							    temp = 'O';
							    break;
							case IDC_P:
							    temp = 'P';
							    break;
							case IDC_Q:
							    temp = 'Q';
							    break;
							case IDC_R:
							    temp = 'R';
							    break;
							case IDC_S:
							    temp = 'S';
							    break;
							case IDC_T:
							    temp = 'T';
							    break;
			    */
			}

		    CheckRadioButton(hDlg, IDC_A, IDC_M, (int)LOWORD(wParam));
		    return TRUE;

		case IDC_FILLED:
		case IDC_UNFILLED:
		case IDC_3D:
		case IDC_3DGLOSS:
		    switch ((int)LOWORD(wParam))
			{
			case IDC_FILLED:
			    FilledCircle = 1;
			    break;
			case IDC_UNFILLED:
			    FilledCircle = 2;
			    break;
			case IDC_3D:
			    FilledCircle = 3;
			    break;
			case IDC_3DGLOSS:
			    FilledCircle = 4;
			    break;
			}
		    CheckRadioButton(hDlg, IDC_FILLED, IDC_3D, (int)LOWORD(wParam));
		    gManp->OthFn.GetFilledCircle(FilledCircle);
		    //			InvalidateRect(hDlg, NULL, FALSE);
		    return TRUE;

		case IDOK:
		    gManp->OthFn.GetPasses(GetDlgItemInt(hDlg, IDC_PARAM1, &bTrans, TRUE));
		    gManp->subtype = temp;
		    switch (gManp->subtype)
			{
			case 'K':
			    fractalspecific[gManp->type].hor = -0.1;
			    fractalspecific[gManp->type].vert = -0.2;
			    fractalspecific[gManp->type].width = 0.65;
			    break;
			case 'L':
			    fractalspecific[gManp->type].hor = -1.4;
			    fractalspecific[gManp->type].vert = -0.96;
			    fractalspecific[gManp->type].width = 2.2;
			    break;
			case 'M':
			    fractalspecific[gManp->type].hor = -3.0;
			    fractalspecific[gManp->type].vert = -1.5;
			    fractalspecific[gManp->type].width = 3.0;
			    break;
			default:
			    fractalspecific[gManp->type].hor = -0.25;
			    fractalspecific[gManp->type].vert = -0.2;
			    fractalspecific[gManp->type].width = 2.5;
			    break;
			}
		    hCtrl = GetDlgItem(hDlg, IDC_DEFAULTPALETTE);
		    gManp->OthFn.GetUseDefaultPalette((BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L));
		    EndDialog(hDlg, TRUE);
		    return TRUE;

		case IDCANCEL:
		    EndDialog(hDlg, FALSE);
		    return FALSE;
		}
	    break;
	}
    return FALSE;
    }

/**************************************************************************
    Dialog Control for Triangles
**************************************************************************/

INT_PTR CALLBACK TriangleDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
    static     char	temp;
    static     UINT	tempParam;
    static     WORD	temp_special;
    HWND		hCtrl;
    BOOL		bTrans;
    char		s[24];

    switch (message)
	{
	case WM_INITDIALOG:
	    temp = gManp->subtype;
	    switch (gManp->subtype)
		{
		case 'A':
		    tempParam = IDC_A;
		    break;
		case 'B':
		    tempParam = IDC_B;
		    break;
		case 'C':
		    tempParam = IDC_C;
		    break;
		case 'D':
		    tempParam = IDC_D;
		    break;
		case 'E':
		    tempParam = IDC_E;
		    break;
		case 'F':
		    tempParam = IDC_F;
		    break;
		case 'G':
		    tempParam = IDC_G;
		    break;
		case 'H':
		    tempParam = IDC_H;
		    break;
		case 'I':
		    tempParam = IDC_I;
		    break;
		case 'J':
		    tempParam = IDC_J;
		    break;
		case 'K':
		    tempParam = IDC_K;
		    break;
		case 'L':
		    tempParam = IDC_L;
		    break;
		case 'M':
		    tempParam = IDC_M;
		    break;
		case 'N':
		    tempParam = IDC_N;
		    break;
		case 'O':
		    tempParam = IDC_O;
		    break;
		case 'P':
		    tempParam = IDC_P;
		    break;
		case 'Q':
		    tempParam = IDC_Q;
		    break;
		case 'R':
		    tempParam = IDC_R;
		    break;
		case 'S':
		    tempParam = IDC_S;
		    break;
		case 'T':
		    tempParam = IDC_T;
		    break;
		case 'U':
		    tempParam = IDC_U;
		    break;
		case 'V':
		    tempParam = IDC_V;
		    break;
		default:				// uninitialised
		    tempParam = IDC_A;
		    temp = 'A';
		    break;
		}

	    CheckRadioButton(hDlg, IDC_A, IDC_V, tempParam);
	    SetDlgItemInt(hDlg, IDC_PARAM1, 8, TRUE);
	    SetDlgItemInt(hDlg, IDC_PARAM2, 8, TRUE);
	    SetDlgItemInt(hDlg, IDC_PARAM3, 9, TRUE);
	    SetDlgItemInt(hDlg, IDC_PARAM4, 4, TRUE);
	    SetDlgItemInt(hDlg, IDC_PARAM5, 6, TRUE);
	    SetDlgItemInt(hDlg, IDC_PARAM6, 3, TRUE);

	    SAFE_SPRINTF(s, "%3.2f", 1.0);
	    SetDlgItemText(hDlg, IDC_PARAM7, s);
	    hCtrl = GetDlgItem(hDlg, IDC_EXPANDPALETTE);
	    SendMessage(hCtrl, BM_SETCHECK, TRUE, 0L);
	    hCtrl = GetDlgItem(hDlg, IDC_STAR);
	    SendMessage(hCtrl, BM_SETCHECK, TRUE, 0L);
	    hCtrl = GetDlgItem(hDlg, IDC_FILLPOLYGON);
	    SendMessage(hCtrl, BM_SETCHECK, TRUE, 0L);
	    SetFocus(GetDlgItem(hDlg, tempParam));
	    return FALSE;

	case WM_COMMAND:
	    switch ((int)LOWORD(wParam))
		{
		case IDC_A:
		case IDC_B:
		case IDC_C:
		case IDC_D:
		case IDC_E:
		case IDC_F:
		case IDC_G:
		case IDC_H:
		case IDC_I:
		case IDC_J:
		case IDC_K:
		case IDC_L:
		case IDC_M:
		case IDC_N:
		case IDC_O:
		case IDC_P:
		case IDC_Q:
		case IDC_R:
		case IDC_S:
		case IDC_T:
		case IDC_U:
		case IDC_V:
		    switch ((int)LOWORD(wParam))
			{
			case IDC_A:
			    temp = 'A';
			    break;
			case IDC_B:
			    temp = 'B';
			    break;
			case IDC_C:
			    temp = 'C';
			    break;
			case IDC_D:
			    temp = 'D';
			    break;
			case IDC_E:
			    temp = 'E';
			    break;
			case IDC_F:
			    temp = 'F';
			    break;
			case IDC_G:
			    temp = 'G';
			    break;
			case IDC_H:
			    temp = 'H';
			    break;
			case IDC_I:
			    temp = 'I';
			    break;
			case IDC_J:
			    temp = 'J';
			    break;
			case IDC_K:
			    temp = 'K';
			    break;
			case IDC_L:
			    temp = 'L';
			    break;
			case IDC_M:
			    temp = 'M';
			    break;
			case IDC_N:
			    temp = 'N';
			    break;
			case IDC_O:
			    temp = 'O';
			    break;
			case IDC_P:
			    temp = 'P';
			    break;
			case IDC_Q:
			    temp = 'Q';
			    break;
			case IDC_R:
			    temp = 'R';
			    break;
			case IDC_S:
			    temp = 'S';
			    break;
			case IDC_T:
			    temp = 'T';
			    break;
			case IDC_U:
			    temp = 'U';
			    break;
			case IDC_V:
			    temp = 'V';
			    break;
			}

		    CheckRadioButton(hDlg, IDC_A, IDC_V, (int)LOWORD(wParam));
		    return TRUE;

		case IDOK:
		    gManp->OthFn.GetPasses(GetDlgItemInt(hDlg, IDC_PARAM1, &bTrans, TRUE));
		    gManp->OthFn.GetRemainder(GetDlgItemInt(hDlg, IDC_PARAM2, &bTrans, TRUE));
		    gManp->OthFn.GetDivisor(GetDlgItemInt(hDlg, IDC_PARAM3, &bTrans, TRUE));
		    gManp->OthFn.GetjAngle(GetDlgItemInt(hDlg, IDC_PARAM4, &bTrans, TRUE));
		    gManp->OthFn.GetwAngle(GetDlgItemInt(hDlg, IDC_PARAM5, &bTrans, TRUE));
		    gManp->OthFn.GetSides(GetDlgItemInt(hDlg, IDC_PARAM6, &bTrans, TRUE));
		    double	Exponent;
		    GetDlgItemText(hDlg, IDC_PARAM7, s, 20);
		    sscanf(s, "%lf", &Exponent);
		    gManp->OthFn.GetExponent(Exponent);
		    gManp->subtype = temp;
		    hCtrl = GetDlgItem(hDlg, IDC_EXPANDPALETTE);
		    gManp->OthFn.GetExpandPalette((BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L));
		    hCtrl = GetDlgItem(hDlg, IDC_STAR);
		    gManp->OthFn.GetPlotStars((BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L));
		    hCtrl = GetDlgItem(hDlg, IDC_FILLPOLYGON);
		    gManp->OthFn.GetFillPolygon((BYTE)SendMessage(hCtrl, BM_GETCHECK, 0, 0L));
		    EndDialog(hDlg, TRUE);
		    return TRUE;

		case IDCANCEL:
		    EndDialog(hDlg, FALSE);
		    return FALSE;
		}
	    break;
	}
    return FALSE;
    }

/**************************************************************************
    Dialog Control for Geometry
**************************************************************************/

#define MAXPOINTS 16
INT_PTR CALLBACK GeometryDlg (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
     {
     static     char	temp;
     static     UINT	tempParam;
     static     WORD	temp_special;
     BOOL		bTrans ;
     int		sides;
     long		count;

     switch (message)
	  {
	  case WM_INITDIALOG:
	        temp = gManp->subtype;
/*
	        switch (subtype)
		    {
		    case 'A':
			tempParam = IDC_A;
			break;
		    case 'B':
			tempParam = IDC_B;
			break;
		    case 'C':
			tempParam = IDC_C;
			break;
		    case 'D':
			tempParam = IDC_D;
			break;
		    default:				// uninitialised
			tempParam = IDC_A;
			temp = 'A';
			break;
		    }
*/
		sides = 7;
		count = 250L; 
		tempParam = IDC_A;
		temp = 'A';

		CheckRadioButton(hDlg, IDC_A, IDC_F, tempParam);
		SetDlgItemInt(hDlg, IDC_PARAM1, 7, TRUE);
		SetDlgItemInt(hDlg, IDC_PARAM2, 250L, TRUE);
		SetFocus(GetDlgItem(hDlg, tempParam));
	        return FALSE ;

	  case WM_COMMAND:
	        switch ((int) LOWORD(wParam))
		    {
		    case IDC_A:
		    case IDC_B:
		    case IDC_C:
		    case IDC_D:
		        switch ((int) LOWORD(wParam))
			    {
			    case IDC_A:
				temp = 'A';
				break;
			    case IDC_B:
				temp = 'B';
				break;
			    case IDC_C:
				temp = 'C';
				break;
			    case IDC_D:
				temp = 'D';
				break;
			    }

			CheckRadioButton(hDlg, IDC_A, IDC_F, (int) LOWORD(wParam));
		        return TRUE ;

		    case IDOK:
			gManp->OthFn.GetCount(GetDlgItemInt(hDlg, IDC_PARAM2, &bTrans, TRUE));
			sides = GetDlgItemInt(hDlg, IDC_PARAM1, &bTrans, TRUE);
			if (sides > MAXPOINTS)
			    sides = MAXPOINTS;
			if (sides < 2)
			    sides = 2;
			gManp->OthFn.GetSides(sides);
			gManp->subtype = temp;
			gManp->OthFn.GetSubtype(gManp->subtype);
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

/**************************************************************************
	Dialog Control for Malthus Fractal Sub Types
**************************************************************************/

INT_PTR CALLBACK MalthusDlg (HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
     {
     static     char	temp;
     static     UINT	tempParam;
     static     WORD	temp_special;
		char	s[100];

     switch (message)
	  {
	  case WM_INITDIALOG:
	        temp = gManp->subtype;
		if (gManp->subtype == 0)
		    {
		    tempParam = IDC_A;
		    temp = 'A';
		    }
		else
		    tempParam = IDC_A + gManp->subtype - 'A';	    // ' ' (space) is uninitilised subtype
		CheckRadioButton(hDlg, IDC_A, IDC_Z, tempParam);
		SAFE_SPRINTF(s, "%f", gManp->param[0]);
		SetDlgItemText(hDlg, IDC_PARAM1, s);
		SAFE_SPRINTF(s, "%f", gManp->param[1]);
		SetDlgItemText(hDlg, IDC_PARAM2, s);
		SAFE_SPRINTF(s, "%f", gManp->param[2]);
		SetDlgItemText(hDlg, IDC_PARAM3, s);
		SAFE_SPRINTF(s, "%f", gManp->param[3]);
		SetDlgItemText(hDlg, IDC_PARAM4, s);
		SetFocus(GetDlgItem(hDlg, tempParam));
	        return FALSE ;

	  case WM_COMMAND:
	        if ((int) LOWORD(wParam) >= IDC_A && (int) LOWORD(wParam) <= IDC_Z)
		    {
		    temp = (int) LOWORD(wParam) - IDC_A + 'A';
		    CheckRadioButton(hDlg, IDC_A, IDC_Z, (int) LOWORD(wParam));
		    return TRUE ;
		    }
	        switch ((int) LOWORD(wParam))
		    {
		    case IDOK:
			GetDlgItemText(hDlg, IDC_PARAM1, s, 100);
			gManp->param[0] = atof(s);
			GetDlgItemText(hDlg, IDC_PARAM2, s, 100);
			gManp->param[1] = atof(s);
			GetDlgItemText(hDlg, IDC_PARAM3, s, 100);
			gManp->param[2] = atof(s);
			GetDlgItemText(hDlg, IDC_PARAM4, s, 100);
			gManp->param[3] = atof(s);
			gManp->subtype = temp;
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
/**************************************************************************
	Dialog Control for Hailstone Sequence
**************************************************************************/

INT_PTR CALLBACK HailstoneDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
    static HailstoneConfig config;
    HWND hCtrl;
    BOOL bTrans;

    switch (message)
	{
	case WM_INITDIALOG:
	    // Initialize from current OthFn settings
	    config.showAxes = gManp->OthFn.GetShowAxesValue();
	    config.showPointLabels = gManp->OthFn.GetShowPointLabelsValue();
	    config.showDots = gManp->OthFn.GetShowDotsValue();
	    config.preset = HailstonePreset::CURRENT_2D;  // Default preset
	    config.startX = -10;
	    config.startY = 6;
	    config.maxIterations = 150;
	    config.detectCycles = true;

	    // Set dialog controls
	    SetDlgItemInt(hDlg, IDC_HAILSTONE_STARTX, config.startX, TRUE);
	    SetDlgItemInt(hDlg, IDC_HAILSTONE_STARTY, config.startY, TRUE);
	    SetDlgItemInt(hDlg, IDC_HAILSTONE_MAXITER, config.maxIterations, FALSE);

	    // Populate preset combobox
	    hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_PRESET);
	    SendMessage(hCtrl, CB_ADDSTRING, 0, (LPARAM)"Current 2D Hailstone");
	    SendMessage(hCtrl, CB_ADDSTRING, 0, (LPARAM)"Simple Collatz");
	    SendMessage(hCtrl, CB_ADDSTRING, 0, (LPARAM)"Symmetric Variant");
	    SendMessage(hCtrl, CB_ADDSTRING, 0, (LPARAM)"Coordinate Swap");
	    SendMessage(hCtrl, CB_ADDSTRING, 0, (LPARAM)"Bounded Growth");
	    SendMessage(hCtrl, CB_SETCURSEL, 0, 0L);  // Select first item

	    hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_DETECTCYCLES);
	    SendMessage(hCtrl, BM_SETCHECK, config.detectCycles ? BST_CHECKED : BST_UNCHECKED, 0L);

	    hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_SHOWAXES);
	    SendMessage(hCtrl, BM_SETCHECK, config.showAxes ? BST_CHECKED : BST_UNCHECKED, 0L);

	    hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_SHOWLABELS);
	    SendMessage(hCtrl, BM_SETCHECK, config.showPointLabels ? BST_CHECKED : BST_UNCHECKED, 0L);

	    hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_SHOWDOTS);
	    SendMessage(hCtrl, BM_SETCHECK, config.showDots ? BST_CHECKED : BST_UNCHECKED, 0L);

	    return TRUE;

	case WM_COMMAND:
	    switch ((int)LOWORD(wParam))
		{
		case IDOK:
		{
		// Get values from dialog
		config.startX = GetDlgItemInt(hDlg, IDC_HAILSTONE_STARTX, &bTrans, TRUE);
		config.startY = GetDlgItemInt(hDlg, IDC_HAILSTONE_STARTY, &bTrans, TRUE);
		config.maxIterations = GetDlgItemInt(hDlg, IDC_HAILSTONE_MAXITER, &bTrans, FALSE);

		if (config.maxIterations < 10) config.maxIterations = 10;
		if (config.maxIterations > 500) config.maxIterations = 500;

		// Get selected preset
		hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_PRESET);
		int presetIndex = (int)SendMessage(hCtrl, CB_GETCURSEL, 0, 0L);
		config.preset = (HailstonePreset)presetIndex;

		hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_DETECTCYCLES);
		config.detectCycles = (BOOL)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);

		hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_SHOWAXES);
		config.showAxes = (BOOL)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);

		hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_SHOWLABELS);
		config.showPointLabels = (BOOL)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);

		hCtrl = GetDlgItem(hDlg, IDC_HAILSTONE_SHOWDOTS);
		config.showDots = (BOOL)SendMessage(hCtrl, BM_GETCHECK, 0, 0L);

		// Update OthFn with the new settings
		gManp->OthFn.GetShowAxes(config.showAxes);
		gManp->OthFn.GetShowPointLabels(config.showPointLabels);
		gManp->OthFn.GetShowDots(config.showDots);

		// Store starting point and max iterations in param array
		gManp->param[0] = (double)config.startX;
		gManp->param[1] = (double)config.startY;
		gManp->param[2] = (double)config.maxIterations;
		gManp->param[3] = (double)presetIndex;  // Store preset selection

		 // --- Pack flags into gManp->param[4] ---
		int flags = 0;
		if (config.showAxes)        flags |= HS_SHOW_AXES;
		if (config.showPointLabels) flags |= HS_SHOW_LABELS;
		if (config.showDots)        flags |= HS_SHOW_DOTS;
		if (config.detectCycles)    flags |= HS_DETECT_CYCLES;

		gManp->param[4] = (double)flags;
		EndDialog(hDlg, TRUE);
		return TRUE;
		}

		case IDCANCEL:
		    EndDialog(hDlg, FALSE);
		    return FALSE;
		}
	    break;
	}
    return FALSE;
    }

/**************************************************************************
    3D Rotation and Lighting Control Dialogue

    Edit rotation, lighting and perspective using Transformation3D.

    Parameter mapping:
        View3D.Rotation[0] - X rotation
        View3D.Rotation[1] - Y rotation
        View3D.Rotation[2] - Z rotation

        View3D.Lighting[0] - Main light azimuth (degrees)
        View3D.Lighting[1] - Main light elevation (degrees)
        View3D.Lighting[2] - Ambient intensity (%)
        View3D.Lighting[3] - Diffuse intensity (%)
        View3D.Lighting[4] - Fill light azimuth (degrees)
        View3D.Lighting[5] - Fill light intensity (%)

        View3D.Perspective - Perspective strength (0-100)

    Defaults:
        Restore the selected subtype's database viewing settings.

    IDOK:
        Validate and commit all ten viewing parameters.

    IDCANCEL:
        Close without modifying the current fractal.

    The caller handles recalculation after IDOK.

    Resource: LIGHTINGCONTROL3DDLG
**************************************************************************/

static const int LightingEditIDs[6] =
    {
    IDC_LIGHT_AZIMUTH,
    IDC_LIGHT_ELEVATION,
    IDC_LIGHT_AMBIENT,
    IDC_LIGHT_DIFFUSE,
    IDC_FILL_AZIMUTH,
    IDC_FILL_INTENSITY
    };

/**************************************************************************
    SetLightingDialogValues()

    Display six lighting values in their corresponding edit controls.

    This function changes dialogue contents only.
**************************************************************************/

static void SetLightingDialogValues(HWND hDlg, const double values[6])
    {
    char buffer[64];

    for (int i = 0; i < 6; i++)
        {
        _snprintf_s(buffer, sizeof(buffer), _TRUNCATE, "%.10g", values[i]);
        SetDlgItemTextA(hDlg, LightingEditIDs[i], buffer);
        }
    }

/**************************************************************************
    GetLightingDialogValues()

    Read and validate all six edit controls.

    Reject:
        Empty or non-numeric values.
        NaN or infinity.
        Values outside the permitted ranges.

    Parameters are copied into the supplied output array only
    when every field is valid.

    Return:
        true  - All six values are valid.
        false - An error was displayed; dialogue remains open.
**************************************************************************/

static bool GetLightingDialogValues(HWND hDlg, double values[6])
    {
    static const double minimum[6] =
        {
          0.0, -90.0, 0.0, 0.0,   0.0, 0.0
        };

    static const double maximum[6] =
        {
        360.0,  90.0, 100.0, 100.0, 360.0, 100.0
        };

    static const char *fieldNames[6] =
        {
        "Main light azimuth",
        "Main light elevation",
        "Ambient intensity",
        "Diffuse intensity",
        "Fill light azimuth",
        "Fill light intensity"
        };

    double temporary[6];
    char buffer[64];
    char trailing;

    for (int i = 0; i < 6; i++)
        {
        GetDlgItemTextA(hDlg, LightingEditIDs[i], buffer, (int)sizeof(buffer));

        /******************************************************************
            The optional second conversion detects unexpected
            non-whitespace characters after the number.
        ******************************************************************/

        if (sscanf_s(buffer, " %lf %c", &temporary[i], &trailing,
            (unsigned)sizeof(trailing)) != 1 ||
            !_finite(temporary[i]) ||
            temporary[i] < minimum[i] ||
            temporary[i] > maximum[i])
            {
            char message[256];

            _snprintf_s(message, sizeof(message), _TRUNCATE, "%s must be between %.0f and %.0f.", fieldNames[i], minimum[i], maximum[i]);
            MessageBoxA(hDlg, message, "3D Lighting Control", MB_OK | MB_ICONEXCLAMATION);
            SetFocus(GetDlgItem(hDlg, LightingEditIDs[i]));
            SendDlgItemMessage(hDlg, LightingEditIDs[i], EM_SETSEL, 0, -1);
            return false;
            }
        }

    /**********************************************************************
        Commit the validated results to the caller's array.
    **********************************************************************/

    for (int i = 0; i < 6; i++)
        values[i] = temporary[i];

    return true;
    }


/**************************************************************************
    Rotation and Lighting Scrollbar Controls

    Map the nine edit fields to their corresponding scrollbars.
    Scrollbars use integer positions; edit fields may contain decimals.
**************************************************************************/

struct RotationLightingScroll
    {
    int EditID;
    int ScrollID;
    int Minimum;
    int Maximum;
    };

static const RotationLightingScroll RLScrolls[] =
    {
    { IDC_X_ROTATION,         IDC_SCROLLBAR_X,               -180, 180 },
    { IDC_Y_ROTATION,         IDC_SCROLLBAR_Y,               -180, 180 },
    { IDC_Z_ROTATION,         IDC_SCROLLBAR_Z,               -180, 180 },
    { IDC_LIGHT_AZIMUTH,      IDC_SCROLLBAR_LIGHT_AZIMUTH,      0, 360 },
    { IDC_LIGHT_ELEVATION,    IDC_SCROLLBAR_LIGHT_ELEVATION,  -90, 90  },
    { IDC_LIGHT_AMBIENT,      IDC_SCROLLBAR_LIGHT_AMBIENT,      0, 100 },
    { IDC_LIGHT_DIFFUSE,      IDC_SCROLLBAR_LIGHT_DIFFUSE,      0, 100 },
    { IDC_FILL_AZIMUTH,       IDC_SCROLLBAR_FILL_AZIMUTH,      0, 360 },
    { IDC_FILL_INTENSITY,     IDC_SCROLLBAR_FILL_INTENSITY,    0, 100 },
    { IDC_PERSPECTIVE,        IDC_SCROLLBAR_PERSPECTIVE,       0, 100 }
    };

static const int RLScrollCount = sizeof(RLScrolls) / sizeof(RLScrolls[0]);


/**************************************************************************
    SyncRotationLightingScrollbar()

    Update one scrollbar from its associated edit control.
    Does not modify the edit field or fractal parameters.
**************************************************************************/

static void SyncRotationLightingScrollbar(HWND hDlg, int Index)
    {
    const RotationLightingScroll &Control = RLScrolls[Index];

    char Buffer[64];
    char Trailing;
    double Value;

    GetDlgItemTextA(hDlg, Control.EditID, Buffer, sizeof(Buffer));

    if (sscanf_s(Buffer, " %lf %c", &Value, &Trailing,
	(unsigned)sizeof(Trailing)) != 1 || !_finite(Value))
	return;

    if (Value < Control.Minimum)
	Value = Control.Minimum;

    if (Value > Control.Maximum)
	Value = Control.Maximum;

    int Position = (int)(Value >= 0.0 ? Value + 0.5 : Value - 0.5);

    SetScrollPos(GetDlgItem(hDlg, Control.ScrollID), SB_CTL, Position, TRUE);
    }


/**************************************************************************
    InitRotationLightingScrollbars()

    Initialise the range and position of all ten scrollbars.
**************************************************************************/

static void InitRotationLightingScrollbars(HWND hDlg)
    {
    for (int i = 0; i < RLScrollCount; i++)
	{
	const RotationLightingScroll &Control = RLScrolls[i];

	HWND hScroll = GetDlgItem(hDlg, Control.ScrollID);

	SetScrollRange(hScroll, SB_CTL, Control.Minimum, Control.Maximum, FALSE);
	SyncRotationLightingScrollbar(hDlg, i);
	}
    }


/**************************************************************************
    HandleRotationLightingScroll()

    Handle scrollbar movement and update the associated edit field.

    Return TRUE when the scrollbar belongs to this dialogue.
**************************************************************************/

static BOOL HandleRotationLightingScroll(HWND hDlg, WPARAM wParam, LPARAM lParam)
    {
    HWND hScroll = (HWND)lParam;

    if (!hScroll)
	return FALSE;

    int ScrollID = GetDlgCtrlID(hScroll);

    for (int i = 0; i < RLScrollCount; i++)
	{
	const RotationLightingScroll &Control = RLScrolls[i];

	if (Control.ScrollID != ScrollID)
	    continue;

	int Position = GetScrollPos(hScroll, SB_CTL);

	switch (LOWORD(wParam))
	    {
	    case SB_LINELEFT:
		Position--;
		break;

	    case SB_LINERIGHT:
		Position++;
		break;

	    case SB_PAGELEFT:
		Position -= 10;
		break;

	    case SB_PAGERIGHT:
		Position += 10;
		break;

	    case SB_THUMBPOSITION:
	    case SB_THUMBTRACK:
		Position = (short)HIWORD(wParam);
		break;

	    case SB_LEFT:
		Position = Control.Minimum;
		break;

	    case SB_RIGHT:
		Position = Control.Maximum;
		break;

	    default:
		return TRUE;
	    }

	if (Position < Control.Minimum)
	    Position = Control.Minimum;

	if (Position > Control.Maximum)
	    Position = Control.Maximum;

	SetScrollPos(hScroll, SB_CTL, Position, TRUE);
	SetDlgItemInt(hDlg, Control.EditID, Position, TRUE);

	return TRUE;
	}

    return FALSE;
    }

/**************************************************************************
    RedrawRotationLightingPreview()

    Read the current rotation and lighting controls and redraw the
    preview cube.

    Invalid or incomplete values are ignored during interactive editing.
    Final validation remains the responsibility of IDOK.

    No current fractal parameters are modified.
**************************************************************************/

static CPreview MengerPreview;				// the main preview class

// a bunch of externs found in MengerSponge.cpp
extern int BuildMengerPreviewGeometry(int depth);
extern void ClearMengerPreviewGeometry();
extern void DrawMengerPreviewGeometry(CPreview& Preview, const double Rotation[3], const double Lighting[6], double Perspective);
extern void LoadMengerParams(void);

static void RedrawRotationLightingPreview(HWND hDlg)
    {
    if (!MengerPreview.OpenDlgFlag)
	return;

    double Values[10];
    char Buffer[64];
    char Trailing;

    /**********************************************************************
	Read all ten controls without displaying validation errors.
    **********************************************************************/

    for (int i = 0; i < RLScrollCount; i++)
	{
	const RotationLightingScroll &Control = RLScrolls[i];

	GetDlgItemTextA(hDlg, Control.EditID, Buffer, sizeof(Buffer));

	if (sscanf_s(Buffer, " %lf %c", &Values[i], &Trailing,
	    (unsigned)sizeof(Trailing)) != 1 ||
	    !_finite(Values[i]) ||
	    Values[i] < Control.Minimum ||
	    Values[i] > Control.Maximum)
	    return;
	}

    /**********************************************************************
	Separate rotation and lighting values.
    **********************************************************************/

    double Rotation[3];
    double Lighting[6];

    for (int i = 0; i < 3; i++)
	Rotation[i] = Values[i];

    for (int i = 0; i < 6; i++)
	Lighting[i] = Values[i + 3];

    const double Perspective = Values[9];

    /**********************************************************************
	Render and display the new preview.
    **********************************************************************/

    DrawMengerPreviewGeometry(MengerPreview, Rotation, Lighting, Perspective);
    MengerPreview.Preview(hDlg);
    }

/**************************************************************************
    Menger preview mouse rotation.

    The rows of MengerOrientation are the transformed X, Y and Z basis
    vectors.  CMatrix uses row vectors and composes X, Y, Z rotations
    in that order.  Mouse increments are post-multiplied so they act
    around the viewer's axes, not the original object's axes.

    The matrix is authoritative while dragging.  The dialog's Euler
    angles are kept in sync for display and final rendering.
**************************************************************************/

static double MengerOrientation[3][3];

static double WrapMengerAngle(double angle)
    {
    while (angle > 180.0) angle -= 360.0;
    while (angle < -180.0) angle += 360.0;
    return angle;
    }

static void SetMengerOrientationFromControls(HWND hDlg)
    {
    double angle[3];
    char buffer[64];
    char trailing;

    for (int i = 0; i < 3; i++)
        {
        GetDlgItemTextA(hDlg, RLScrolls[i].EditID, buffer, sizeof(buffer));
        if (sscanf_s(buffer, " %lf %c", &angle[i], &trailing,
            (unsigned)sizeof(trailing)) != 1 || !_finite(angle[i]))
            return;
        }

    CMatrix mat;
    mat.InitTransformation(0.0, 0.0, 0.0, angle[0], angle[1], angle[2]);

    for (int i = 0; i < 3; i++)
        {
        const double x = (i == 0) ? 1.0 : 0.0;
        const double y = (i == 1) ? 1.0 : 0.0;
        const double z = (i == 2) ? 1.0 : 0.0;
        mat.DoTransformation(&MengerOrientation[i][0], &MengerOrientation[i][1], &MengerOrientation[i][2], x, y, z);
        }
    }

/**************************************************************************
    ApplyMengerMouseRotation()

    Apply one screen-relative incremental rotation to the CURRENT
    orientation.  No Euler angle is used as the incremental state.
**************************************************************************/

static void ApplyMengerMouseRotation(double xAngle, double yAngle, double zAngle)
    {
    CMatrix delta;
    delta.InitTransformation(0.0, 0.0, 0.0, xAngle, yAngle, zAngle);

    double increment[3][3];
    double result[3][3];

    for (int i = 0; i < 3; i++)
        {
        const double x = (i == 0) ? 1.0 : 0.0;
        const double y = (i == 1) ? 1.0 : 0.0;
        const double z = (i == 2) ? 1.0 : 0.0;
        delta.DoTransformation(&increment[i][0], &increment[i][1], &increment[i][2], x, y, z);
        }

    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            {
            result[i][j] = 0.0;
            for (int k = 0; k < 3; k++)
                result[i][j] += MengerOrientation[i][k] * increment[k][j];
            }

    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            MengerOrientation[i][j] = result[i][j];
    }

/**************************************************************************
    UpdateMengerRotationControls()

    Decompose the current rotation matrix using ManpWIN's X-Y-Z
    Euler convention.  Choose the equivalent solution nearest the
    displayed values to reduce slider jumps around +/-90 degrees.
**************************************************************************/

static void UpdateMengerRotationControls(HWND hDlg)
    {
    const double degrees = 57.29577; // same conversion as CMatrix
    double sy = MengerOrientation[0][2];
    if (sy > 1.0) sy = 1.0;
    if (sy < -1.0) sy = -1.0;

    double angle[3];
    angle[1] = asin(sy) * degrees;

    if (fabs(MengerOrientation[0][0]) + fabs(MengerOrientation[0][1]) > 1.0e-8)
        {
        angle[0] = atan2(-MengerOrientation[1][2], MengerOrientation[2][2]) * degrees;
        angle[2] = atan2(-MengerOrientation[0][1], MengerOrientation[0][0]) * degrees;
        }
    else
        {
        // At gimbal lock retain the previous Z value.  The full
        // orientation still exists in MengerOrientation.
        char buffer[64];
        GetDlgItemTextA(hDlg, RLScrolls[2].EditID, buffer, sizeof(buffer));
        angle[2] = atof(buffer);
        const double combination = atan2(MengerOrientation[1][0], MengerOrientation[1][1]) * degrees;
        angle[0] = (sy >= 0.0) ? combination - angle[2] : angle[2] - combination;
        }

    for (int i = 0; i < 3; i++)
        angle[i] = WrapMengerAngle(angle[i]);

    // X+180, 180-Y, Z+180 describes the same orientation.
    double alternate[3] =
        {
        WrapMengerAngle(angle[0] + 180.0),
        WrapMengerAngle((angle[1] >= 0.0) ? 180.0 - angle[1] : -180.0 - angle[1]),
        WrapMengerAngle(angle[2] + 180.0)
        };

    double cost[2] = { 0.0, 0.0 };
    for (int i = 0; i < 3; i++)
        {
        char buffer[64];
        GetDlgItemTextA(hDlg, RLScrolls[i].EditID, buffer, sizeof(buffer));
        const double previous = atof(buffer);
        const double d1 = WrapMengerAngle(angle[i] - previous);
        const double d2 = WrapMengerAngle(alternate[i] - previous);
        cost[0] += d1 * d1;
        cost[1] += d2 * d2;
        }

    const double *chosen = (cost[1] < cost[0]) ? alternate : angle;

    for (int i = 0; i < 3; i++)
        {
        char buffer[64];
        _snprintf_s(buffer, sizeof(buffer), _TRUNCATE, "%.10g", chosen[i]);
        SetDlgItemTextA(hDlg, RLScrolls[i].EditID, buffer);
        SyncRotationLightingScrollbar(hDlg, i);
        }
    }

/**************************************************************************
    Initialise the rotation, lighting and perspective edit controls
    from the supplied 3D viewing configuration.

    Used for dialogue initialisation and restoring database defaults.
**************************************************************************/

static void Set3DDialogValues(HWND hDlg, const Transformation3D& View3D)
    {
    char Buffer[64];

    for (int i = 0; i < 3; i++)
	{
	_snprintf_s(Buffer, sizeof(Buffer), _TRUNCATE, "%.10g", WrapMengerAngle(View3D.Rotation[i]));
	SetDlgItemTextA(hDlg, RLScrolls[i].EditID, Buffer);
	}

    SetLightingDialogValues(hDlg, View3D.Lighting);

    _snprintf_s(Buffer, sizeof(Buffer), _TRUNCATE, "%.10g", View3D.Perspective);
    SetDlgItemTextA(hDlg, IDC_PERSPECTIVE, Buffer);
    }

/**************************************************************************
    Compare two 3D viewing configurations.

    Return true if rotation, lighting or perspective differs.

    Allow for rounding when values pass through dialogue edit controls
    and equivalent rotation angles.
**************************************************************************/

static bool Different3DSettings(const Transformation3D& A, const Transformation3D& B)
    {
    const double Tolerance = 1.0e-4;

    for (int i = 0; i < 3; i++)
	{
	if (fabs(WrapMengerAngle(A.Rotation[i] - B.Rotation[i])) > Tolerance)
	    return true;
	}

    for (int i = 0; i < 6; i++)
	{
	if (fabs(A.Lighting[i] - B.Lighting[i]) > Tolerance)
	    return true;
	}

    return fabs(A.Perspective - B.Perspective) > Tolerance;
    }

/**************************************************************************
    LightingControlDlg()

    Handle the 3D Rotation and Lighting Control modal dialogue.

    Initialise three rotation controls and six lighting controls.
    Synchronise scrollbars and edit fields.

    All parameters are validated before any are committed.

    This procedure does not start a render itself.
    The caller receives IDOK only when valid values were committed.
**************************************************************************/

INT_PTR CALLBACK LightingControlDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
    static int DraggingPreview = 0;      // 0 = none, 1 = left, 2 = right
    static POINT LastMouse = { 0, 0 };
    static BOOL MengerDefaultsRequested = FALSE;

    switch (message)
	{
	case WM_INITDIALOG:
	    {
	    DraggingPreview = FALSE;
	    MengerDefaultsRequested = FALSE;

	    /**************************************************************
		Initialise rotation, lighting and perspective controls.
	    **************************************************************/

	    Set3DDialogValues(hDlg, gManp->View3D);

	    InitRotationLightingScrollbars(hDlg);
	    SetMengerOrientationFromControls(hDlg);

	    /**************************************************************
		Initialise the Menger preview.

		Convert from dialogue units to screen pixels.
	    **************************************************************/

	    RECT PreviewRect = { 20, 98, 130, 190 };

	    MapDialogRect(hDlg, &PreviewRect);

	    MengerPreview.HorOffset = (WORD)PreviewRect.left;
	    MengerPreview.VertOffset = (WORD)PreviewRect.top;
	    MengerPreview.PreviewWidth = (WORD)(PreviewRect.right - PreviewRect.left);
	    MengerPreview.PreviewHeight = (WORD)(PreviewRect.bottom - PreviewRect.top);

	    SetDlgItemInt(hDlg, IDC_DEPTH, 2, FALSE);
	    BuildMengerPreviewGeometry(2);

	    if (MengerPreview.InitPreview(hDlg) != 0)
		{
		MessageBoxA(hDlg, "Unable to initialise Menger preview.", "ManpWIN", MB_OK | MB_ICONEXCLAMATION);
		}
	    else
		{
		MengerPreview.PreviewDib.ClearDib(0, 0, 0);
		RedrawRotationLightingPreview(hDlg);
		}

	    return TRUE;
	    }

	case WM_LBUTTONDOWN:
	case WM_RBUTTONDOWN:
	    {
	    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
	    RECT PreviewRect = { 20, 98, 130, 190 };
	    MapDialogRect(hDlg, &PreviewRect);

	    if (MengerPreview.OpenDlgFlag && PtInRect(&PreviewRect, pt))
		{
		SetMengerOrientationFromControls(hDlg);
		DraggingPreview = (message == WM_LBUTTONDOWN) ? 1 : 2;
		LastMouse = pt;
		SetCapture(hDlg);
		return TRUE;
		}
	    break;
	    }

	case WM_MOUSEMOVE:
	    {
	    if (!DraggingPreview || GetCapture() != hDlg)
		break;

	    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
	    const int dx = pt.x - LastMouse.x;
	    const int dy = pt.y - LastMouse.y;
	    LastMouse = pt;

	    if (dx == 0 && dy == 0)
		return TRUE;

	    const double sensitivity = 0.5;  // degrees per mouse pixel

	    if (DraggingPreview == 1)
		ApplyMengerMouseRotation(-dy * sensitivity, -dx * sensitivity, 0.0);
	    else
		ApplyMengerMouseRotation(0.0, 0.0, dx * sensitivity);

	    UpdateMengerRotationControls(hDlg);
	    RedrawRotationLightingPreview(hDlg);
	    return TRUE;
	    }

	case WM_LBUTTONUP:
	case WM_RBUTTONUP:
	    {
	    const int button = (message == WM_LBUTTONUP) ? 1 : 2;
	    if (DraggingPreview == button)
		{
		DraggingPreview = 0;
		if (GetCapture() == hDlg)
		    ReleaseCapture();
		return TRUE;
		}
	    break;
	    }

	case WM_CAPTURECHANGED:
	    DraggingPreview = 0;
	    return TRUE;

	case WM_CONTEXTMENU:
	    {
	    // Prevent the dialog's context menu after right-dragging.
	    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
	    if (pt.x != -1 || pt.y != -1)
		{
		ScreenToClient(hDlg, &pt);
		RECT PreviewRect = { 20, 98, 130, 190 };
		MapDialogRect(hDlg, &PreviewRect);
		if (PtInRect(&PreviewRect, pt))
		    return TRUE;
		}
	    break;
	    }

	case WM_HSCROLL:
	    {
	    if (HandleRotationLightingScroll(hDlg, wParam, lParam))
		{
		SetMengerOrientationFromControls(hDlg);
		RedrawRotationLightingPreview(hDlg);
		return TRUE;
		}

	    break;
	    }

	case WM_PAINT:
	    {
	    PAINTSTRUCT ps;

	    BeginPaint(hDlg, &ps);
	    EndPaint(hDlg, &ps);

	    if (MengerPreview.OpenDlgFlag)
		MengerPreview.Preview(hDlg);

	    return TRUE;
	    }

	case WM_COMMAND:
	    {
	    int ControlID = LOWORD(wParam);

	    /**************************************************************
		Update scrollbar when an edit field loses focus.
	    **************************************************************/

	    if (HIWORD(wParam) == EN_KILLFOCUS)
		{
		for (int i = 0; i < RLScrollCount; i++)
		    {
		    if (RLScrolls[i].EditID == ControlID)
			{
			SyncRotationLightingScrollbar(hDlg, i);
			if (i < 3)
			    SetMengerOrientationFromControls(hDlg);
			RedrawRotationLightingPreview(hDlg);
			return TRUE;
			}
		    }
		}

	    switch (ControlID)
		{
		case IDC_DEPTH:
		    {
		    /******************************************************
			Rebuild the cached Menger geometry at the
			requested preview depth.

			Keep the current rotation and lighting.
		    ******************************************************/

		    BOOL Valid = FALSE;
		    const int Depth = (int)GetDlgItemInt(hDlg, IDC_DEPTH, &Valid, FALSE);

		    if (!Valid || Depth < 0 || Depth > 8)
			{
			MessageBoxA(hDlg, "Preview depth must be between 0 and 8.", "ManpWIN", MB_OK | MB_ICONEXCLAMATION);
			return TRUE;
			}

		    if (BuildMengerPreviewGeometry(Depth) < 0)
			{
			MessageBoxA(hDlg, "Unable to generate preview geometry at this depth.", "ManpWIN", MB_OK | MB_ICONEXCLAMATION);
			return TRUE;
			}

		    RedrawRotationLightingPreview(hDlg);
		    return TRUE;
		    }

		case IDC_LIGHT_DEFAULTS:
		    {
		    /******************************************************
			Restore the selected subtype's default 3D settings.

			Do not modify the current fractal until OK.
		    ******************************************************/

		    Set3DDialogValues(hDlg, gManp->GetDefault3DSettings());

		    for (int i = 0; i < RLScrollCount; i++)
			SyncRotationLightingScrollbar(hDlg, i);

		    SetMengerOrientationFromControls(hDlg);
		    MengerDefaultsRequested = TRUE;
		    RedrawRotationLightingPreview(hDlg);
		    return TRUE;
		    }

		case IDOK:
		    {
		    Transformation3D View3D;
		    char Buffer[64];
		    char Trailing;

		    /******************************************************
			Validate all three rotation parameters.
		    ******************************************************/

		    for (int i = 0; i < 3; i++)
			{
			const RotationLightingScroll& Control = RLScrolls[i];

			GetDlgItemTextA(hDlg, Control.EditID, Buffer, sizeof(Buffer));

			if (sscanf_s(Buffer, " %lf %c", &View3D.Rotation[i], &Trailing, (unsigned)sizeof(Trailing)) != 1 ||
			    !_finite(View3D.Rotation[i]) ||
			    View3D.Rotation[i] < Control.Minimum ||
			    View3D.Rotation[i] > Control.Maximum)
			    {
			    MessageBoxA(hDlg, "Rotation angles must be between -180 and 180 degrees.", "3D Rotation and Lighting Control", MB_OK | MB_ICONEXCLAMATION);
			    SetFocus(GetDlgItem(hDlg, Control.EditID));
			    SendDlgItemMessage(hDlg, Control.EditID, EM_SETSEL, 0, -1);
			    return TRUE;
			    }
			}

		    /******************************************************
			Validate all six lighting parameters.
		    ******************************************************/

		    if (!GetLightingDialogValues(hDlg, View3D.Lighting))
			return TRUE;

		    /******************************************************
			Validate perspective.
		    ******************************************************/

		    GetDlgItemTextA(hDlg, IDC_PERSPECTIVE, Buffer, sizeof(Buffer));

		    if (sscanf_s(Buffer, " %lf %c", &View3D.Perspective, &Trailing, (unsigned)sizeof(Trailing)) != 1 ||
			!_finite(View3D.Perspective) ||
			View3D.Perspective < 0.0 ||
			View3D.Perspective > 100.0)
			{
			MessageBoxA(hDlg, "Perspective must be between 0 and 100.", "3D Rotation and Lighting Control", MB_OK | MB_ICONEXCLAMATION);
			SetFocus(GetDlgItem(hDlg, IDC_PERSPECTIVE));
			return TRUE;
			}

		    /******************************************************
			Restore the complete subtype configuration if
			Defaults was requested.
		    ******************************************************/

		    if (MengerDefaultsRequested)
			LoadMengerParams();

		    /******************************************************
			All ten values are valid.

			Commit the complete 3D viewing configuration.
		    ******************************************************/

		    gManp->Using3DandLighting = Different3DSettings(View3D, gManp->GetDefault3DSettings());
		    gManp->View3D = View3D;

		    ClearMengerPreviewGeometry();
		    MengerPreview.ClosePreview();
		    EndDialog(hDlg, IDOK);

		    return TRUE;
		    }

		case IDCANCEL:
		    {
		    gManp->Using3DandLighting = false;
		    ClearMengerPreviewGeometry();
		    MengerPreview.ClosePreview();
		    EndDialog(hDlg, IDCANCEL);
		    return TRUE;
		    }
		}

	    break;
	    }
	}

    return FALSE;
    }

