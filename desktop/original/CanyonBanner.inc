 // Local space shares the authored banner's orientation and pole foot elevations.
 static void canyonBanner(Part& p,const CourseScene& scene,uint32_t id,double outer,double roadY){
  p.canvas=true;
  p.halfWidth=outer*.86;
  p.height=p.halfWidth*.193;
  const double w=p.halfWidth,h=p.height*.5;
  using Tint=std::array<float,3>;
  auto vertex=[&](double x,double y,double z,Tint c){
   Vec q=p.center+p.side*x+Vec{0,y,0}+p.forward*z;
   return SceneVertex{float(q.x),float(q.y),float(q.z),c[0],c[1],c[2],1.f};
  };
  auto quad=[&](auto& out,SceneVertex a,SceneVertex b,SceneVertex c,SceneVertex d){
   out.push_back(SceneTriangle{id,{a,b,c}});
   out.push_back(SceneTriangle{id,{a,c,d}});
  };
  const Tint linen{.99f,.957f,.89f},ink{.066f,.062f,.056f},hem{.8f,.735f,.65f};
  // Keep the printed checks in the fabric itself, with no overlapping planes.
  for(int i=0;i<32;i++){
   double l=w*(i/16.-1),r=l+w/16;
   int col=std::min(i,31-i);
   auto strip=[&](double y,double top,Tint c){
    quad(p.cloth,vertex(l,y,0,c),vertex(r,y,0,c),vertex(r,top,0,c),vertex(l,top,0,c));
   };
   strip(-h,-h+.05,hem);strip(h-.05,h,hem);
   if(col>=1&&col<=3){
    strip(-h+.05,-h*.69,linen);strip(h*.69,h-.05,linen);
    for(int row=0;row<3;row++)strip((row-1.5)*.46*h,(row-.5)*.46*h,(row+col)%2?ink:linen);
   }else strip(-h+.05,h-.05,linen);
  }
  std::string frame="APEX_CHECK_FLAG_FRAME_"+std::to_string(p.gate);
  for(int sign:{-1,1}){
   double foot=roadY-p.center.y-1.;
   for(const auto&t:scene.triangles)if(scene.names[t.object]==frame)
    for(auto v:t.vertices)if(sign*across(p,v)>0)foot=std::min(foot,v.y-p.center.y);
   const double pole=sign*outer;
   auto tube=[&](double low,double high,double radius){
    for(int j=0;j<8;j++){
     auto corner=[&](int k,double y){
      double a=k*pi/4;
      float light=float(.53+.23*std::cos(a+.9)+.17*std::pow(std::max(0.,std::sin(a)),8));
      return vertex(pole+radius*std::cos(a),y,radius*std::sin(a),{light*.97f,light,light*1.04f});
     };
     quad(p.support,corner(j,low),corner(j,high),corner(j+1,high),corner(j+1,low));
    }
   };
   tube(foot,h+.48,.124);tube(h+.48,h+.56,.146);
   for(int edge:{-1,1}){
    double x=sign*w,y=edge*(h-.055),anchor=edge*(h+.22);
    tube(anchor-.075,anchor+.075,.15);
    for(double z:{-.025,.025}){
     const Tint rope{.32f,.224f,.14f};
     quad(p.support,vertex(x,y-.060,z,rope),vertex(pole,anchor-.060,z,rope),
          vertex(pole,anchor+.060,z,rope),vertex(x,y+.060,z,rope));
    }
   }
  }
 }
