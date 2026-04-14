#ifndef LINEARSCAN_HPP
#define LINEARSCAN_HPP

// don't include other headfiles
#include <string>
#include <vector>
#include <set>

class Location {
public:
    // return a string that represents the location
    virtual std::string show() const = 0;
    virtual int getId() const = 0;
};

class Register : public Location {
private:
    int regId;
public:
    Register(int regId) {
        this->regId = regId;
    }
    virtual std::string show() const {
        return "reg" + std::to_string(regId);
    }
    virtual int getId() const {
        return regId;
    }
};

class StackSlot : public Location {
public:
    StackSlot() {}
    virtual std::string show() const {
        return "stack";
    }
    virtual int getId() const {
        return -1;
    }
};

struct LiveInterval {
    int startpoint;
    int endpoint;
    Location* location = nullptr;
};

class LinearScanRegisterAllocator {
private:
    int regNum;
    std::vector<int> freeRegisters;
    
    struct CompareEndpoint {
        bool operator()(const LiveInterval* a, const LiveInterval* b) const {
            return a->endpoint < b->endpoint;
        }
    };
    
    std::set<LiveInterval*, CompareEndpoint> active;

    void expireOldIntervals(LiveInterval& i) {
        auto it = active.begin();
        while (it != active.end()) {
            if ((*it)->endpoint >= i.startpoint) {
                return;
            }
            freeRegisters.push_back((*it)->location->getId());
            active.erase(it++);
        }
    }

    void spillAtInterval(LiveInterval& i) {
        auto spill_it = active.end();
        --spill_it;
        LiveInterval* spill = *spill_it;
        if (spill->endpoint > i.endpoint) {
            i.location = spill->location;
            spill->location = new StackSlot();
            active.erase(spill_it);
            active.insert(&i);
        } else {
            i.location = new StackSlot();
        }
    }

public:
    LinearScanRegisterAllocator(int regNum) {
        this->regNum = regNum;
        for (int i = regNum - 1; i >= 0; --i) {
            freeRegisters.push_back(i);
        }
    }

    void linearScanRegisterAllocate(std::vector<LiveInterval>& intervalList) {
        active.clear();
        freeRegisters.clear();
        for (int i = regNum - 1; i >= 0; --i) {
            freeRegisters.push_back(i);
        }
        
        for (size_t k = 0; k < intervalList.size(); ++k) {
            LiveInterval& i = intervalList[k];
            expireOldIntervals(i);
            if (active.size() == (size_t)regNum) {
                spillAtInterval(i);
            } else {
                int regId = freeRegisters.back();
                freeRegisters.pop_back();
                i.location = new Register(regId);
                active.insert(&i);
            }
        }
    }
};

#endif
