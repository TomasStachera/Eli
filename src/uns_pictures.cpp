#include "uns_pictures.h"

//(*InternalHeaders(uns_pictures)
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/msgdlg.h>
#include <wx/dc.h>
#include <wx/dcclient.h>
#include <wx/image.h>
//*)

//(*IdInit(uns_pictures)
const wxWindowID uns_pictures::ID_CHOICE1 = wxNewId();
const wxWindowID uns_pictures::ID_CHOICE2 = wxNewId();
const wxWindowID uns_pictures::ID_CHECKBOX1 = wxNewId();
const wxWindowID uns_pictures::ID_BUTTON1 = wxNewId();
const wxWindowID uns_pictures::ID_BUTTON2 = wxNewId();
const wxWindowID uns_pictures::ID_CHOICE3 = wxNewId();
const wxWindowID uns_pictures::ID_BUTTON3 = wxNewId();
const wxWindowID uns_pictures::ID_PANEL1 = wxNewId();
//*)

BEGIN_EVENT_TABLE(uns_pictures,wxDialog)
    //(*EventTable(uns_pictures)
    //*)
END_EVENT_TABLE()

uns_pictures::uns_pictures(wxWindow* parent,PDAT *pd,int src1,int src2,int src3,wxString object_name,int dim_width,int dim_height,int offsetx,wxWindowID id,const wxPoint& pos,const wxSize& size)
{
    mode =0;
    //(*Initialize(uns_pictures)
    wxBoxSizer* BoxSizer1;
    wxBoxSizer* BoxSizer2;
    wxBoxSizer* BoxSizer3;
    wxBoxSizer* BoxSizer4;
    wxBoxSizer* BoxSizer5;
    wxStaticBoxSizer* StaticBoxSizer1;
    wxStaticBoxSizer* StaticBoxSizer2;
    wxStaticBoxSizer* StaticBoxSizer3;
    wxStaticBoxSizer* StaticBoxSizer4;
    wxStaticBoxSizer* StaticBoxSizer5;
    wxStaticBoxSizer* StaticBoxSizer6;

    Create(parent, id, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE, _T("id"));
    SetClientSize(wxDefaultSize);
    Move(wxDefaultPosition);
    BoxSizer1 = new wxBoxSizer(wxHORIZONTAL);
    BoxSizer2 = new wxBoxSizer(wxVERTICAL);
    StaticBoxSizer1 = new wxStaticBoxSizer(wxHORIZONTAL, this, _("Detected objects"));
    DetectedObject = new wxChoice(this, ID_CHOICE1, wxDefaultPosition, wxDefaultSize, 0, 0, 0, wxDefaultValidator, _T("ID_CHOICE1"));
    StaticBoxSizer1->Add(DetectedObject, 1, wxALL, 5);
    BoxSizer2->Add(StaticBoxSizer1, 1, wxALL|wxEXPAND, 5);
    StaticBoxSizer2 = new wxStaticBoxSizer(wxHORIZONTAL, this, _("Picture type"));
    PictureType = new wxChoice(this, ID_CHOICE2, wxDefaultPosition, wxDefaultSize, 0, 0, 0, wxDefaultValidator, _T("ID_CHOICE2"));
    StaticBoxSizer2->Add(PictureType, 1, wxALL, 5);
    BoxSizer2->Add(StaticBoxSizer2, 1, wxALL|wxEXPAND, 5);
    StaticBoxSizer3 = new wxStaticBoxSizer(wxHORIZONTAL, this, _("Object contour"));
    ShowObjectContour = new wxCheckBox(this, ID_CHECKBOX1, _("Show"), wxDefaultPosition, wxDefaultSize, 0, wxDefaultValidator, _T("ID_CHECKBOX1"));
    ShowObjectContour->SetValue(false);
    StaticBoxSizer3->Add(ShowObjectContour, 1, wxALL, 5);
    BoxSizer2->Add(StaticBoxSizer3, 1, wxALL|wxEXPAND, 5);
    StaticBoxSizer4 = new wxStaticBoxSizer(wxHORIZONTAL, this, _("Show detail/back"));
    Detail_but = new wxButton(this, ID_BUTTON1, _("Detail/back"), wxDefaultPosition, wxDefaultSize, 0, wxDefaultValidator, _T("ID_BUTTON1"));
    StaticBoxSizer4->Add(Detail_but, 1, wxALL, 5);
    BoxSizer2->Add(StaticBoxSizer4, 1, wxALL|wxEXPAND, 5);
    StaticBoxSizer5 = new wxStaticBoxSizer(wxHORIZONTAL, this, _("Scrap object"));
    ScrapObject = new wxButton(this, ID_BUTTON2, _("Scrap selected object"), wxDefaultPosition, wxDefaultSize, 0, wxDefaultValidator, _T("ID_BUTTON2"));
    StaticBoxSizer5->Add(ScrapObject, 1, wxALL, 5);
    BoxSizer2->Add(StaticBoxSizer5, 1, wxALL|wxEXPAND, 5);
    BoxSizer4 = new wxBoxSizer(wxHORIZONTAL);
    BoxSizer4->Add(180,50,1, wxALL, 5);
    BoxSizer2->Add(BoxSizer4, 1, wxALL|wxEXPAND, 5);
    StaticBoxSizer6 = new wxStaticBoxSizer(wxHORIZONTAL, this, _("Exported object"));
    Exported_object = new wxChoice(this, ID_CHOICE3, wxDefaultPosition, wxDefaultSize, 0, 0, 0, wxDefaultValidator, _T("ID_CHOICE3"));
    StaticBoxSizer6->Add(Exported_object, 1, wxALL, 5);
    BoxSizer2->Add(StaticBoxSizer6, 1, wxALL|wxEXPAND, 5);
    BoxSizer5 = new wxBoxSizer(wxHORIZONTAL);
    Export_object = new wxButton(this, ID_BUTTON3, _("Export"), wxDefaultPosition, wxDefaultSize, 0, wxDefaultValidator, _T("ID_BUTTON3"));
    BoxSizer5->Add(Export_object, 1, wxALL, 5);
    BoxSizer2->Add(BoxSizer5, 1, wxALL|wxEXPAND, 5);
    BoxSizer1->Add(BoxSizer2, 1, wxALL, 5);
    BoxSizer3 = new wxBoxSizer(wxHORIZONTAL);
    Panel1 = new wxPanel(this, ID_PANEL1, wxDefaultPosition, wxSize(1000,750), wxTAB_TRAVERSAL, _T("ID_PANEL1"));
    BoxSizer3->Add(Panel1, 1, wxALL|wxEXPAND, 5);
    BoxSizer1->Add(BoxSizer3, 5, wxALL|wxEXPAND, 5);
    SetSizer(BoxSizer1);
    BoxSizer1->SetSizeHints(this);

    Panel1->Connect(wxEVT_PAINT,(wxObjectEventFunction)&uns_pictures::OnPanel1Paint,0,this);
    Connect(ID_CHOICE1, wxEVT_COMMAND_CHOICE_SELECTED, (wxObjectEventFunction)&uns_pictures::OnDetectedObjectSelect);
    Connect(ID_CHOICE2, wxEVT_COMMAND_CHOICE_SELECTED, (wxObjectEventFunction)&uns_pictures::OnPictureTypeSelect);
    Connect(ID_CHECKBOX1, wxEVT_COMMAND_CHECKBOX_CLICKED, (wxObjectEventFunction)&uns_pictures::OnShowObjectContourClick);
    Connect(ID_BUTTON1, wxEVT_COMMAND_BUTTON_CLICKED, (wxObjectEventFunction)&uns_pictures::OnDetail_butClick);
    Connect(ID_BUTTON2, wxEVT_COMMAND_BUTTON_CLICKED, (wxObjectEventFunction)&uns_pictures::OnScrapObjectClick);
    Connect(ID_BUTTON3, wxEVT_COMMAND_BUTTON_CLICKED, (wxObjectEventFunction)&uns_pictures::OnExport_objectClick);
    //*)

    isDisplayedImage=false;
    pd_local=pd;
    px_points.clear();
   PX pp;
   was_detail=false;


    if((src1<0)||(src1>19))src1=0;
     if((src2<0)||(src2>19))src2=0;

     PictureType->Append(wxString::Format(wxT("Picture %d"),src1));
     PictureType->Append(wxString::Format(wxT("Picture %d"),src2));
     PictureType->Append(wxString::Format(wxT("Picture %d"),src3));
     PictureType->SetSelection(0);
     int offset=offsetx;



    for(unsigned i=0;i<pd->obj.size();i++)
    {
        if(pd->obj[i].object_name==object_name)
        {
            DetectedObject->Append(object_name+wxString::Format(wxT(" %d"),i));
       if(pd->obj[i].bounding_rect_x>offset) pp.start_rect.x=pd->obj[i].bounding_rect_x-offset;
       else pp.start_rect.x=pd->obj[i].bounding_rect_x;
        if(pd->obj[i].bounding_rect_y>offset)pp.start_rect.y=pd->obj[i].bounding_rect_y-offset;
        else pp.start_rect.y=pd->obj[i].bounding_rect_y;
        if((dim_height==0)&&(dim_width==0))
        {
          pp.end_rect.x=pd->obj[i].bounding_rect_x+pd->obj[i].bounding_rect_width+offset;
        pp.end_rect.y=pd->obj[i].bounding_rect_y+pd->obj[i].bounding_rect_height+offset;
        }
        else
        {
           pp.end_rect.x=pd->obj[i].bounding_rect_x+dim_width+offset;
           pp.end_rect.y=pd->obj[i].bounding_rect_y+dim_height+offset;

        }

        pp.pos=i;
        px_points.push_back(pp);
        }

    }

      GenerateDisplPicture(pd->imgx[src1]);
}

uns_pictures::~uns_pictures()
{
    //(*Destroy(uns_pictures)
    //*)
}


void uns_pictures::OnExport_objectClick(wxCommandEvent& event)
{
}

void uns_pictures::OnScrapObjectClick(wxCommandEvent& event)
{
}

void uns_pictures::OnDetail_butClick(wxCommandEvent& event)
{
  int selx=wxAtoi(PictureType->GetStringSelection().AfterLast(' '));
    cv::Mat copied=pd_local->imgx[selx].clone();
    unsigned selx2=wxAtoi(DetectedObject->GetStringSelection().AfterLast(' '));
     cv::Mat copied2;
    if(copied.channels()==1)cv::cvtColor(copied,copied2,cv::COLOR_GRAY2BGR);
    else copied2=copied;


     for(unsigned i=0;i<px_points.size();i++)
     {
         if(selx2==px_points[i].pos)
         {
           cv::Rect roiRect(px_points[i].start_rect.x, px_points[i].start_rect.y, px_points[i].end_rect.x-px_points[i].start_rect.x, px_points[i].end_rect.y-px_points[i].start_rect.y);
             if(was_detail)
             {
                  Scalar line_color(0,0,255);
                int thickness=2;
                 cv::rectangle(copied2,px_points[i].start_rect,px_points[i].end_rect,line_color,thickness);
               GenerateDisplPicture(copied2);
               was_detail=false;
             }
             else
             {
               cv::Mat roix=copied(roiRect);
            GenerateDisplPicture(roix);
             was_detail=true;
             }

            Update();
            Refresh();

            return;
         }
     }


}

void uns_pictures::OnShowObjectContourClick(wxCommandEvent& event)
{
    Scalar line_color(255,0,0);
    int selx=wxAtoi(PictureType->GetStringSelection().AfterLast(' '));
    cv::Mat copied=pd_local->imgx[selx].clone();
    cv::Mat copied2;
    if(copied.channels()==1)cv::cvtColor(copied,copied2,cv::COLOR_GRAY2BGR);
    else copied2=copied;
    int thickness=2;
    if(ShowObjectContour->GetValue())
    {
       for(unsigned i=0;i<px_points.size();i++)
        {
        cv::rectangle(copied2,px_points[i].start_rect,px_points[i].end_rect,line_color,thickness);
        }
    }


GenerateDisplPicture(copied2);
Update();
Refresh();
}

void uns_pictures::OnPictureTypeSelect(wxCommandEvent& event)
{
    int selx=wxAtoi(PictureType->GetStringSelection().AfterLast(' '));
    cv::Mat copied=pd_local->imgx[selx].clone();
    ShowObjectContour->SetValue(false);
    GenerateDisplPicture(copied);
Update();
Refresh();
}

void uns_pictures::OnDetectedObjectSelect(wxCommandEvent& event)
{
  int selx=wxAtoi(PictureType->GetStringSelection().AfterLast(' '));
    cv::Mat copied=pd_local->imgx[selx].clone();
    unsigned selx2=wxAtoi(DetectedObject->GetStringSelection().AfterLast(' '));
      cv::Mat copied2;
    if(copied.channels()==1)cv::cvtColor(copied,copied2,cv::COLOR_GRAY2BGR);
    else copied2=copied;
     Scalar line_color(0,0,255);
         int thickness=2;

       for(unsigned i=0;i<px_points.size();i++)
     {
         if(selx2==px_points[i].pos)
         {
           cv::rectangle(copied2,px_points[i].start_rect,px_points[i].end_rect,line_color,thickness);
            GenerateDisplPicture(copied2);
            Update();
            Refresh();
            return;
         }
     }


}

/*************************************************************************
Function draw restangle which display ROI area
*************************************************************************/
void uns_pictures::DrawRectRegion(int x1,int y1,int x2,int y2)
{
    wxPaintDC dc(Panel1);
    dc.SetPen(wxPen(*wxRED,2,wxPENSTYLE_SOLID));
    dc.DrawLine(x1,y1,x2,y1);
    dc.DrawLine(x2,y1,x2,y2);
    dc.DrawLine(x2,y2,x1,y2);
    dc.DrawLine(x1,y2,x1,y1);

}

/*******************************************************
Function draw displayed picture on panel
*******************************************************/

void uns_pictures::DrawBitmatPic(int clear)
{
    wxPaintDC dc(Panel1);
    wxBitmap bitmap1;
   if(clear==0) dc.Clear(); // clear panel area,
   try
   {

     //if(img==0) return -1; // if image pointer is not set return -1;
     if(isDisplayedImage) // if displayed image is alocated read it and draw in result panel
     {

wxImage wx_tmp;



  wx_tmp=wxImage(displayed_Image.cols,displayed_Image.rows,displayed_Image.data,true);

       bitmap1= wxBitmap(wx_tmp);
        dc.DrawBitmap(bitmap1,1,1);
       if(mode==1) DrawRectRegion(g_x1,g_y1,g_x2,g_y2);

     }
   }
       catch( cv::Exception& e )
    {
    std::string str=e.err;
    wxString pv(str.c_str(),wxConvUTF8);
    wxMessageBox(pv,_("OpenCv error"),wxICON_ERROR);
    }
}

/*****************************************************
Function is called when window must be redraw
******************************************************/
void uns_pictures::OnPanel1Paint(wxPaintEvent& event)
{
 DrawBitmatPic(1);

}

/************************************************************
Function transformed displayed image to dimension according actual
window size.
*************************************************************/
int uns_pictures::GenerateDisplPicture(Mat img)
{

try
{

      wxSize size=GetSize();//Get window dimension
    int width=size.GetWidth(); //calculate maximal posible width in display window
    int heigth=(size.GetHeight()/4)*3; //calculate maximal posible height in display window

    int im_width=img.cols; //input image width
    int im_height=img.rows; //input image height

    float ratio_w=(float)width/(float)im_width;
  float ratio_h=(float)heigth/(float)im_height;

  int ra1=(int)(ratio_w*(float)im_height);
  float tot_ratio;
     if(ra1>heigth)tot_ratio=ratio_h;
     else tot_ratio=ratio_w;
         Mat img_x;


           if (img.type()==CV_8UC1)
           {
               cvtColor(img, img_x, COLOR_GRAY2RGB);

            //displayed_Image=(new_width,new_heigth,img_x.depth(),img_x.channels());
           resize(img_x,displayed_Image,displayed_Image.size(),tot_ratio,tot_ratio,INTER_LINEAR ); // resize final image to new sizes
           }
           else
           {
                    //    displayed_Image=(new_width,new_heigth,img_x.depth(),img_x.channels());
       resize(img,displayed_Image,displayed_Image.size(),tot_ratio,tot_ratio,INTER_LINEAR ); // resize final image to new sizes
           }
           x_size=im_width*tot_ratio;
           y_size=im_height*tot_ratio;
           x_ratio=1/tot_ratio;
           y_ratio=1/tot_ratio;

 cvtColor(displayed_Image,displayed_Image,COLOR_RGB2BGR);
isDisplayedImage=true;
}
        catch( cv::Exception& e )
    {
    std::string str=e.err;
    wxString pv(str.c_str(),wxConvUTF8);
    wxMessageBox(pv,_("OpenCv error"),wxICON_ERROR);
    }

    return 0;
}

