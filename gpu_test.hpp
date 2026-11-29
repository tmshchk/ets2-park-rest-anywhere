#pragma once
void test_gpu(){
    gfx::Probe probe;assert(probe.create());assert(!IsWindowVisible(probe.hwnd));
    ui::Model m;m.screen=ui::Screen::menu;m.game=probe.hwnd;m.now=42000;m.baseline=360;
    m.job.active=m.job.deadline_valid=m.job.route_valid=true;m.job.deadline=42720;m.job.route_seconds=9000;
    m.job.cargo=L"Industrial equipment";m.job.source=L"Hamburg";m.job.destination=L"Berlin";ui::publish(m);ui::select(360);
    gfx::Ptr<ID3D11Texture2D> backbuffer;
    assert(SUCCEEDED(probe.chain->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(backbuffer.out()))));
    gfx::Ptr<ID3D11RenderTargetView> target;assert(SUCCEEDED(probe.device->CreateRenderTargetView(backbuffer.p,nullptr,target.out())));
    float background[]={0.2f,0.3f,0.4f,1};probe.context->ClearRenderTargetView(target.p,background);
    probe.context->OMSetRenderTargets(1,&target.p,nullptr);
    probe.context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    D3D11_VIEWPORT before{7,13,640,400,0.2f,0.9f};probe.context->RSSetViewports(1,&before);
    D3D11_BLEND_DESC bd{};bd.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    gfx::Ptr<ID3D11BlendState> blend;assert(SUCCEEDED(probe.device->CreateBlendState(&bd,blend.out())));
    float blend_factor[]={0.1f,0.2f,0.3f,0.4f};probe.context->OMSetBlendState(blend.p,blend_factor,0x12345678);
    unsigned frames=gfx::frames;
    gfx::draw(probe.chain,true);
    if(gfx::frames!=frames+1)printf("GPU failure: stage=%d HRESULT=0x%08lx\n",gfx::stage.load(),gfx::last_error.load());
    assert(gfx::frames==frames+1);
    D3D11_PRIMITIVE_TOPOLOGY topology{};probe.context->IAGetPrimitiveTopology(&topology);assert(topology==D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    UINT count=1;D3D11_VIEWPORT after{};probe.context->RSGetViewports(&count,&after);assert(count==1&&!memcmp(&before,&after,sizeof(before)));
    gfx::Ptr<ID3D11RenderTargetView> restored;probe.context->OMGetRenderTargets(1,restored.out(),nullptr);assert(restored.p==target.p);
    gfx::Ptr<ID3D11BlendState> restored_blend;float restored_factor[4]{};UINT mask=0;
    probe.context->OMGetBlendState(restored_blend.out(),restored_factor,&mask);
    assert(restored_blend.p==blend.p&&mask==0x12345678&&!memcmp(blend_factor,restored_factor,sizeof(blend_factor)));
    D3D11_TEXTURE2D_DESC desc{};backbuffer->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.MiscFlags=0;
    gfx::Ptr<ID3D11Texture2D> staging;assert(SUCCEEDED(probe.device->CreateTexture2D(&desc,nullptr,staging.out())));
    probe.context->CopyResource(staging.p,backbuffer.p);D3D11_MAPPED_SUBRESOURCE mapped{};
    assert(SUCCEEDED(probe.context->Map(staging.p,0,D3D11_MAP_READ,0,&mapped)));
    auto first=static_cast<unsigned char*>(mapped.pData);assert(first[0]<40&&first[1]<55&&first[2]<70);
    FILE* image=fopen("gpu-preview.bmp","wb");assert(image);
    BITMAPFILEHEADER file{};BITMAPINFOHEADER info{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info);file.bfSize=file.bfOffBits+desc.Width*desc.Height*4;
    info.biSize=sizeof(info);info.biWidth=LONG(desc.Width);info.biHeight=-LONG(desc.Height);info.biPlanes=1;info.biBitCount=32;info.biCompression=BI_RGB;
    fwrite(&file,sizeof(file),1,image);fwrite(&info,sizeof(info),1,image);
    // Convert the actual RGBA backbuffer readback to BMP's BGRA pixels.
    std::vector<unsigned char> row(desc.Width*4);
    for(unsigned y=0;y<desc.Height;++y){auto source=first+y*mapped.RowPitch;
        for(unsigned x=0;x<desc.Width;++x){row[x*4]=source[x*4+2];row[x*4+1]=source[x*4+1];row[x*4+2]=source[x*4];row[x*4+3]=source[x*4+3];}
        fwrite(row.data(),row.size(),1,image);
    }fclose(image);probe.context->Unmap(staging.p,0);
    probe.context->OMSetRenderTargets(0,nullptr,nullptr);gfx::release(restored.p);gfx::release(target.p);gfx::release(backbuffer.p);
    assert(SUCCEEDED(probe.chain->ResizeBuffers(0,1024,768,DXGI_FORMAT_UNKNOWN,0)));
    gfx::draw(probe.chain,true);assert(gfx::frames==frames+2);
    assert(gfx::start());assert(gfx::installed);probe.chain->Present(0,DXGI_PRESENT_TEST);gfx::stop();ui::publish({});
    puts("PASS: real DX11 WARP rendering/readback, state restoration, ResizeBuffers, Present hook, hidden windows only");
}
