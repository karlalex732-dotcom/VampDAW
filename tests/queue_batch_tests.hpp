#pragma once
#include "queue.hpp"
#include <functional>
#include <vector>

static void queueBatchTests(){
    pluto::Mpsc<int,4> events;
    std::vector<int> seen;
    auto collect=[&](int value){seen.push_back(value);};
    check(events.push(1)&&events.push(2),"Queue first MIDI batch");
    events.consumeBatch(false,[&](int value){
        collect(value);
        if(value==1)check(events.push(3),"Queue a new event inside the callback");
    });
    check(seen==std::vector<int>({1,2}),"Concurrent arrivals cannot extend a MIDI batch");
    events.consumeBatch(false,collect);
    check(seen==std::vector<int>({1,2,3}),"The next batch receives the new event exactly once");

    for(int i=0;i<4;i++)check(events.push(10+i),"Fill the wrapped queue before panic");
    check(!events.push(14),"Reject excess MIDI when the queue is full");
    events.consumeBatch(true,collect);
    check(events.push(20),"Panic frees all previous slots");
    events.consumeBatch(false,collect);
    check(seen==std::vector<int>({1,2,3,20}),"Panic discards old events but preserves new input");

    // Pause publication inside push() after reserving the first slot. This
    // simulates a delayed producer deterministically, without sleeps or races.
    struct Delayed {
        int value=0;
        std::function<void()> beforePublish;
        Delayed& operator=(const Delayed&source){
            if(source.beforePublish)source.beforePublish();
            value=source.value;
            return *this;
        }
    };
    pluto::Mpsc<Delayed,4> delayed;
    seen.clear();
    auto receive=[&](const Delayed&event){collect(event.value);};
    check(delayed.push({1,[&]{
        check(delayed.push({2,{}}),"Second producer publishes before the first");
        delayed.consumeBatch(true,receive);
        check(delayed.push({3,{}}),"Publish after the panic barrier");
    }}),"Complete the first delayed publication");
    delayed.consumeBatch(false,receive);
    check(seen==std::vector<int>({3}),"Unpublished pre-panic events stay discarded across callbacks");
}
