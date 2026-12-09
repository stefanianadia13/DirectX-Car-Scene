#include <cstddef>
#include <dshow.h>


class DirectShowBaseObject {

private:
	IGraphBuilder* graphBuilder = NULL;
	IMediaControl* mediaControl = NULL;
	IMediaEventEx* mediaEvent = NULL;
	IMediaSeeking* mediaSeeking = NULL;
public:

	UINT WM_GRAPHNOTIFY;

	DirectShowBaseObject(HWND hWnd, LPCWSTR filepath)
	{
		WM_GRAPHNOTIFY = WM_APP + 1;
		HRESULT hr = CoCreateInstance(CLSID_FilterGraph, NULL,
			CLSCTX_INPROC_SERVER, IID_IGraphBuilder, (void**)&graphBuilder);

		hr = graphBuilder->QueryInterface(IID_IMediaControl, (void**)&mediaControl);
		hr = graphBuilder->QueryInterface(IID_IMediaEventEx, (void**)&mediaEvent);
		hr = graphBuilder->QueryInterface(IID_IMediaSeeking, (void**)&mediaSeeking);

		hr = graphBuilder->RenderFile(filepath, NULL);

		mediaEvent->SetNotifyWindow((OAHWND)hWnd, WM_GRAPHNOTIFY, 0);
	}

	void StartPlay() {
		mediaControl->Run();
	}

	void Pause() {
		mediaControl->Pause();
	}

	void Stop() {
		mediaControl->Stop();
	}

	void Rewind() {
		REFERENCE_TIME rtNow = 1;
		mediaSeeking->SetPositions(
			&rtNow, AM_SEEKING_RelativePositioning,
			NULL, AM_SEEKING_NoPositioning
		);
	}

	void HandleGraphEvent()
	{
		long evCode;
		LONG_PTR param1, param2;

		while (SUCCEEDED(mediaEvent->GetEvent(&evCode, &param1, &param2, 0)))
		{
			mediaEvent->FreeEventParams(evCode, param1, param2);
			switch (evCode)
			{
			case EC_COMPLETE:  // Fall through.   
			case EC_USERABORT: // Fall through.   
			case EC_ERRORABORT:
				return;
			}
		}
	}
};