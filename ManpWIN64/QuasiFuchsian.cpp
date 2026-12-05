/*
   QuasiFuchsian.cpp - a module for rendering Quasi Fuchsian fractals
   Thanks to Paul Bourke July 2026  

   Written in Microsoft Visual C++ by Paul de Leeuw.
*/

#include "OtherFunctions.h"
#include "Manp.h"
#include "resource.h"

int	COtherFunctions::RunQuasiFuchsian()
    {
    switch (subtype)
	{
	case 0:			// Apollonian Circles (IFS)
	    return RunApollonianIFS();
	case 1:			// Apollonian Gasket (DFS)
	    return RunQuasiFuchsianDFS();
	case 2:			// Quasi-Fuchsian Limit Set (DFS) (We have a variety of transformation tables)
	case 3:
	case 4:
	case 5:
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
	case 11:
	case 12:
	case 13:
	case 14:
	case 15:
	case 16:
	case 17:
	case 18:
	case 19:
	case 20:
	case 21:
	case 22:
	case 23:
	case 24:
	case 25:
	case 26:
	case 27:
	    return RunKleinianDFS();
#ifdef STOCHASTIC
	case 28:
	    return RunKleinianStochastic();
#endif
	default:
	    MessageBox(hwnd, "Unknown Quasi Fuchsian subtype", "ManpWIN", MB_ICONEXCLAMATION | MB_OK);
	    return -1;
	}
    }

static int FuchsianPtr = 0;
static int FuchsianNum = 0;

/**************************************************************************
    setup_Fuchsian()

    Count the available Quasi-Fuchsian formulas in FuchsianSpecific[].
    The final database entry must have a NULL name.
**************************************************************************/

int setup_Fuchsian(void)
    {
    if (!FuchsianNum)
	{
	while (FuchsianSpecific[FuchsianNum].name)
	    FuchsianNum++;
	}
    return 0;
    }

/**************************************************************************
    LoadFuchsianParams()

    Load the default parameters, maximum iterations
    and starting view for the selected Quasi-Fuchsian formula.
**************************************************************************/

void LoadFuchsianParams(void)
    {
    const int subtype = gManp->subtype;

    for (int i = 0; i < NUMPARAM; i++)
	gManp->param[i] = FuchsianSpecific[subtype].paramvalue[i];

    gManp->threshold = FuchsianSpecific[subtype].maxIteration;

    gManp->hor = FuchsianSpecific[subtype].xmin;
    gManp->vert = FuchsianSpecific[subtype].ymin;
    gManp->mandel_width = FuchsianSpecific[subtype].width;
    }

/**************************************************************************
    SelectFuchsianDlg()

    Display the available Quasi-Fuchsian formulas and update the subtype
    from the selected database entry.
**************************************************************************/

INT_PTR CALLBACK SelectFuchsianDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
    {
    static int index;

    switch (message)
	{
	case WM_INITDIALOG:
	    {
	    SetDlgItemText(hDlg, ID_LISTTITLE, "Quasi-Fuchsian Fractals");

	    for (int i = 0; i < FuchsianNum; i++)
		{
		SendDlgItemMessage(hDlg, IDM_LSYSTEM, LB_ADDSTRING, 0,
		    (LPARAM)(LPSTR)FuchsianSpecific[i].name);
		}

	    SendDlgItemMessage(hDlg, IDM_LSYSTEM, LB_SETCURSEL,
		(WPARAM)FuchsianPtr, 0L);

	    return TRUE;
	    }

	case WM_COMMAND:
	    {
	    switch (LOWORD(wParam))
		{
		case IDOK:
		{
		index = (int)SendDlgItemMessage(hDlg, IDM_LSYSTEM,
		    LB_GETCURSEL, 0, 0L);

		if (index == LB_ERR)
		    {
		    MessageBox(hDlg, "No Choice selected",
			"Select From a List",
			MB_OK | MB_ICONEXCLAMATION);
		    return TRUE;
		    }

		FuchsianPtr = index;
		gManp->subtype = FuchsianPtr;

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
		    index = (int)SendDlgItemMessage(hDlg, IDM_LSYSTEM,
			LB_GETCURSEL, 0, 0L);

		    if (index == LB_ERR)
			{
			MessageBox(hDlg, "No Choice selected",
			    "Select From a List",
			    MB_OK | MB_ICONEXCLAMATION);
			return TRUE;
			}

		    FuchsianPtr = index;
		    gManp->subtype = FuchsianPtr;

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
