#pragma once
#include<_Common.h>
#include<_Model.h>
#include<_SkyBx.h>
#include<_Camera.h>
#include<_Prlx.h>
#include<_Player.h>

class _KbMs {
	public:
		_KbMs();
		virtual ~_KbMs();

		void keyPressed(_Model*);
		void keyPressed(_SkyBx*);
		void keyPressed(_Camera*, float);	//held keys, deltaT
		void keyPressed(_Prlx*);
		void keyPressed(_Player*);

		void keyDown();
		void keyUp();


		void mouseEventDown(_Model*, double, double);
		void mouseEventUp();

		void mouseMove(_Model*, double, double);
		void mouseWheel(_Model*, double);
		void mouseMove(_Camera*, double, double);	//look around: mouse movement dx, dy

		double prevMy;
		double prevMx;

		bool isMseTra; //isMouseTranslate
		bool isMseRot; //isMouseRotate

		bool keyHeld[256];	//keys currently down

		WPARAM wparam;

	private:

	protected:

};

