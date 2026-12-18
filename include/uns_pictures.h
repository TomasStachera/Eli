#ifndef UNS_PICTURES_H
#define UNS_PICTURES_H

//(*Headers(uns_pictures)
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/panel.h>
#include <wx/sizer.h>

#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/core/types_c.h>
//*)
#include "commands_main.h"
using namespace cv;

class uns_pictures: public wxDialog
{
    public:

        uns_pictures(wxWindow* parent,PDAT *pd,int src1,int src2,int src3,wxString object_name,wxString object_file,int dim_width=0,int dim_height=0,int offsetx=0,wxWindowID id=wxID_ANY,const wxPoint& pos=wxDefaultPosition,const wxSize& size=wxDefaultSize);
        virtual ~uns_pictures();

        //(*Declarations(uns_pictures)
        wxButton* Detail_but;
        wxButton* Export_object;
        wxButton* ScrapObject;
        wxCheckBox* ShowObjectContour;
        wxChoice* DetectedObject;
        wxChoice* Exported_object;
        wxChoice* PictureType;
        wxPanel* Panel1;
        //*)

    protected:

        //(*Identifiers(uns_pictures)
        static const wxWindowID ID_CHOICE1;
        static const wxWindowID ID_CHOICE2;
        static const wxWindowID ID_CHECKBOX1;
        static const wxWindowID ID_BUTTON1;
        static const wxWindowID ID_BUTTON2;
        static const wxWindowID ID_CHOICE3;
        static const wxWindowID ID_BUTTON3;
        static const wxWindowID ID_PANEL1;
        //*)

    private:

        //(*Handlers(uns_pictures)
        void OnExport_objectClick(wxCommandEvent& event);
        void OnScrapObjectClick(wxCommandEvent& event);
        void OnDetail_butClick(wxCommandEvent& event);
        void OnShowObjectContourClick(wxCommandEvent& event);
        void OnPictureTypeSelect(wxCommandEvent& event);
        void OnDetectedObjectSelect(wxCommandEvent& event);
        //*)
        void DrawRectRegion(int x1,int y1,int x2,int y2);
        void DrawBitmatPic(int clear);
        void OnPanel1Paint(wxPaintEvent& event);
        int GenerateDisplPicture(Mat img);
        int FindHighestFileIndex(const wxString& dirPath, const wxString& prefix = "test_");
        bool EnsureSubdirectoryExists(const wxString& parentDir, const wxString& subDirName);
        bool ExportTextData(int index,wxString pathx);

        struct PX{
            unsigned pos; // position on object structure
          Point start_rect; //Start point of rectangle
          Point end_rect;  //End point of rectange
        };

        bool was_detail;


        Mat displayed_Image;
		int x_size,y_size;
		Scalar colour;
		bool isDisplayedImage;
		int mode;
		int g_x1,g_y1,g_x2,g_y2;
		PDAT *pd_local;
		float x_ratio,y_ratio; //ration between width(height) of image and panel dimension
		std::vector<PX> px_points;
		wxString export_dir;

        DECLARE_EVENT_TABLE()
};

#endif
