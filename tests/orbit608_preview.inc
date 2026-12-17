            {
                app->mode=0;app->select(0);app->openQuickFind();paint();capture(L"quick-find");
                app->quickQuery=L"midi";app->quickFilter();paint();capture(L"quick-midi");app->closeQuickFind();
                app->mode=2;paint();capture(L"orbit-sequencer");
                app->mode=7;paint();capture(L"orbit-automation");
                app->mode=4;if(app->project.tracks.size()>4)app->select(4);paint();
                if(auto source=app->editingSample()){
                    auto& t=app->channel(app->selected);auto old=t.slices;
                    t.slices=sliceSample(*source,8);app->activePad=2;
                    if(t.slices.size()>2){app->audioSelectA=t.slices[2].start;app->audioSelectB=t.slices[2].end;}
                    if(app->labPending.valid()){app->labPending.wait();app->tickLabWave();}
                    paint();capture(L"orbit-sample");t.slices=std::move(old);app->audioSelectA=app->audioSelectB=0;app->activePad=0;
                }else capture(L"orbit-sample");
                app->select(0);app->mode=0;app->automationVisible=false;
            }
