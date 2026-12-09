#include <d3dx9.h>

class MyDrawingBaseObject
{
	protected:
		LPDIRECT3DDEVICE9  d3dDevice;
	public:
		float translationX = 0, translationY = 0, translationZ = 0;
		float rotationX = 0;
		float rotationY = 0;
		float rotationZ = 0;
		float scale = 1;

		MyDrawingBaseObject(LPDIRECT3DDEVICE9   d3dDevice)
		{
			this->d3dDevice = d3dDevice;
		}

		void SetWorldTransform()
		{
			D3DXMATRIX matWorld, matTranslation, matRotationX, matRotationY, matRotationZ, matScale;

			D3DXMatrixIdentity(&matTranslation);
			D3DXMatrixIdentity(&matRotationX);
			D3DXMatrixIdentity(&matRotationY);
			D3DXMatrixIdentity(&matRotationZ);
			D3DXMatrixIdentity(&matScale);

			D3DXMatrixTranslation(&matTranslation, translationX, translationY, translationZ);
			D3DXMatrixRotationX(&matRotationX, rotationX);
			D3DXMatrixRotationY(&matRotationY, rotationY);
			D3DXMatrixRotationZ(&matRotationZ, rotationZ);
			D3DXMatrixScaling(&matScale, scale, scale, scale);

			matWorld = matScale * matRotationX * matRotationY * matRotationZ * matTranslation;

			d3dDevice->SetTransform(D3DTS_WORLD, &matWorld);
		}
};

template <class T>
class CustomVertexObject : public MyDrawingBaseObject
{

private:
	LPDIRECT3DVERTEXBUFFER9 vertexBuffer = NULL;
	DWORD fvf;
public:
	CustomVertexObject<T>(LPDIRECT3DDEVICE9 d3dDevice, int numberOfElements, T arrayOfElements[], DWORD fvf) : MyDrawingBaseObject(d3dDevice)
	{
		this->fvf = fvf;
		UINT sizeOfStructure = sizeof(T);
		d3dDevice->CreateVertexBuffer(numberOfElements * sizeOfStructure, 0, fvf, D3DPOOL_DEFAULT, &vertexBuffer, NULL);
		T* pVertices = nullptr;
		vertexBuffer->Lock(0, sizeof(arrayOfElements), (void**)&pVertices, 0);
		memcpy(pVertices, arrayOfElements, numberOfElements * sizeOfStructure);
		vertexBuffer->Unlock();
	}

	~CustomVertexObject()
	{
		if (vertexBuffer)
		{
			vertexBuffer->Release();
		}
	}

	void DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount)
	{
		d3dDevice->SetStreamSource(0, vertexBuffer, 0, sizeof(T));
		d3dDevice->SetFVF(fvf);
		SetWorldTransform();
		d3dDevice->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount);
	}
};

template <class T>
class CustomVertexIndexedObject : public  MyDrawingBaseObject
{

private:
	LPDIRECT3DVERTEXBUFFER9 vertexBuffer = NULL;
	LPDIRECT3DINDEXBUFFER9 indexBuffer = NULL;
	DWORD fvf;

	void FillIndexBuffer(int numberOfElementsIndexBuffer, short indices[]) {
		d3dDevice->CreateIndexBuffer(numberOfElementsIndexBuffer * sizeof(short), 0, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &indexBuffer, NULL);
		VOID* pVerticesIndices;
		indexBuffer->Lock(0, sizeof(indices), (void**)&pVerticesIndices, 0);
		memcpy(pVerticesIndices, indices, numberOfElementsIndexBuffer * sizeof(short));
		indexBuffer->Unlock();
	}

	void FillVertexBuffer(int numberOfElements, T arrayOfElements[], DWORD fvf) {
		this->fvf = fvf;
		UINT sizeOfStructure = sizeof(T);
		d3dDevice->CreateVertexBuffer(numberOfElements * sizeOfStructure, 0, fvf, D3DPOOL_DEFAULT, &vertexBuffer, NULL);
		T* pVertices = nullptr;
		vertexBuffer->Lock(0, sizeof(arrayOfElements), (void**)&pVertices, 0);
		memcpy(pVertices, arrayOfElements, numberOfElements * sizeOfStructure);
		vertexBuffer->Unlock();
	}
public:
	CustomVertexIndexedObject<T>(LPDIRECT3DDEVICE9 d3dDevice, int numberOfElements, T arrayOfElements[], DWORD fvf, int numberOfElementsIndexBuffer, short indices[]) :
		MyDrawingBaseObject(d3dDevice) {

		FillVertexBuffer(numberOfElements, arrayOfElements, fvf);

		FillIndexBuffer(numberOfElementsIndexBuffer, indices);
	}

	void DrawIndexPrimitive(D3DPRIMITIVETYPE PrimitiveType, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex, UINT primCount)
	{
		d3dDevice->SetStreamSource(0, vertexBuffer, 0, sizeof(T));
		d3dDevice->SetIndices(indexBuffer);
		d3dDevice->SetFVF(fvf);
		d3dDevice->SetTransform(D3DTS_WORLD, this->SetWorldTransform());
		d3dDevice->DrawIndexedPrimitive(PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount);
	}
};

class CustomMeshObject : public  MyDrawingBaseObject
{

private:
	LPD3DXMESH              Mesh = NULL; 
	D3DMATERIAL9* MeshMaterials = NULL; 
	LPDIRECT3DTEXTURE9* MeshTextures = NULL; 
	DWORD                   NumMaterials = 0L;   
public:
	CustomMeshObject(LPDIRECT3DDEVICE9   d3dDevice) : MyDrawingBaseObject(d3dDevice) {
	}

	~CustomMeshObject()
	{
		if (MeshMaterials != NULL)
			delete[] MeshMaterials;

		if (MeshTextures)
		{
			for (DWORD i = 0; i < NumMaterials; i++)
			{
				if (MeshTextures[i])
					MeshTextures[i]->Release();
			}
			delete[] MeshTextures;
		}
		if (Mesh != NULL)
			Mesh->Release();

	}

	void LoadMesh(LPCSTR meshPath)
	{
		LPD3DXBUFFER pD3DXMtrlBuffer;

		D3DXLoadMeshFromX(meshPath, D3DXMESH_SYSTEMMEM,
			d3dDevice, NULL,
			&pD3DXMtrlBuffer, NULL, &NumMaterials,
			&Mesh);
		D3DXMATERIAL* d3dxMaterials = (D3DXMATERIAL*)pD3DXMtrlBuffer->GetBufferPointer();
		MeshMaterials = new D3DMATERIAL9[NumMaterials];
		MeshTextures = new LPDIRECT3DTEXTURE9[NumMaterials];

		for (DWORD i = 0; i < NumMaterials; i++)
		{
			MeshMaterials[i] = d3dxMaterials[i].MatD3D;

			MeshMaterials[i].Ambient = MeshMaterials[i].Diffuse;

			MeshTextures[i] = NULL;
			if (d3dxMaterials[i].pTextureFilename != NULL &&
				lstrlen(d3dxMaterials[i].pTextureFilename) > 0)
			{
				HRESULT hr = D3DXCreateTextureFromFileA(
					d3dDevice,
					d3dxMaterials[i].pTextureFilename,
					&MeshTextures[i]
				);

				if (FAILED(hr))
				{
					MessageBoxA(NULL, d3dxMaterials[i].pTextureFilename, "Nu gasesc textura", MB_OK);
				}
			}
		}

		pD3DXMtrlBuffer->Release();

	}

	void DrawMesh()
	{
		SetWorldTransform();

		d3dDevice->SetRenderState(D3DRS_LIGHTING, TRUE); 

		for (DWORD i = 0; i < NumMaterials; i++)
		{
			d3dDevice->SetMaterial(&MeshMaterials[i]);
			d3dDevice->SetTexture(0, MeshTextures[i]);

			Mesh->DrawSubset(i);
		}
	}
};