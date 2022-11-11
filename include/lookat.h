#ifndef LOOK_AT_H

#define LOOK_AT_H

void computeLookAt(const float *eye,const float *look,const float *upVector,float *matrix);
void computeView(const float *eye,const float *look,const float *upVector,float *matrix);
void computeProjection(float fov,float aspect,float nearPlane,float farPlane,float *matrix);

#endif
