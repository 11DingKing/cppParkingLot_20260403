#ifndef FEE_RATE_H
#define FEE_RATE_H

#include "common.h"
#include "member.h"
#include <cmath>
#include <ctime>

class FeeRate {
public:
    FeeRate() 
        : freeMinutes_(30), 
          rateTier1_(5.0), 
          rateTier2_(8.0), 
          tier1ThresholdHours_(2.0),
          dailyMax_(50.0) {}
    
    int getFreeMinutes() const { return freeMinutes_; }
    double getRateTier1() const { return rateTier1_; }
    double getRateTier2() const { return rateTier2_; }
    double getTier1ThresholdHours() const { return tier1ThresholdHours_; }
    double getDailyMax() const { return dailyMax_; }
    
    void setFreeMinutes(int minutes) { 
        freeMinutes_ = minutes; 
        LOG_INFO("免费时长设置为: " + std::to_string(minutes) + " 分钟");
    }
    void setRateTier1(double rate) { 
        rateTier1_ = rate; 
        LOG_INFO("第一阶梯费率设置为: " + std::to_string(rate) + " 元/小时");
    }
    void setRateTier2(double rate) { 
        rateTier2_ = rate; 
        LOG_INFO("第二阶梯费率设置为: " + std::to_string(rate) + " 元/小时");
    }
    void setTier1ThresholdHours(double hours) { 
        tier1ThresholdHours_ = hours; 
        LOG_INFO("第一阶梯阈值设置为: " + std::to_string(hours) + " 小时");
    }
    void setDailyMax(double max) { 
        dailyMax_ = max; 
        LOG_INFO("每日封顶设置为: " + std::to_string(max) + " 元");
    }
    
    void setHourlyRate(double rate) { 
        rateTier1_ = rate;
        rateTier2_ = rate;
        LOG_INFO("小时费率设置为: " + std::to_string(rate) + " 元");
    }
    
    double getHourlyRate() const { return rateTier1_; }
    
    double calculate(double hours, const Member* member = nullptr) const {
        if (hours * 60 <= freeMinutes_) {
            return 0.0;
        }
        
        double totalMinutes = hours * 60;
        double remainingMinutes = totalMinutes - freeMinutes_;
        double fee = 0.0;
        
        if (remainingMinutes <= tier1ThresholdHours_ * 60) {
            fee = (remainingMinutes / 60.0) * rateTier1_;
        } else {
            double tier1Minutes = tier1ThresholdHours_ * 60;
            double tier2Minutes = remainingMinutes - tier1Minutes;
            fee = (tier1Minutes / 60.0) * rateTier1_ + (tier2Minutes / 60.0) * rateTier2_;
        }
        
        if (member && member->isValid()) {
            fee *= member->getDiscount();
        }
        
        return std::round(fee * 100) / 100;
    }
    
    double calculateWithEntryTime(time_t entryTime, time_t exitTime, const Member* member = nullptr) const {
        double totalMinutes = difftime(exitTime, entryTime) / 60.0;
        double totalHours = totalMinutes / 60.0;
        
        int fullDays = static_cast<int>(totalHours / 24.0);
        double remainingHours = totalHours - fullDays * 24.0;
        
        double totalFee = 0.0;
        
        if (fullDays == 0) {
            if (totalMinutes <= freeMinutes_) {
                return 0.0;
            }
            
            double billableHours = (totalMinutes - freeMinutes_) / 60.0;
            
            if (billableHours <= tier1ThresholdHours_) {
                totalFee = billableHours * rateTier1_;
            } else {
                totalFee = tier1ThresholdHours_ * rateTier1_ + 
                          (billableHours - tier1ThresholdHours_) * rateTier2_;
            }
            
            if (totalFee > dailyMax_) {
                totalFee = dailyMax_;
            }
        } else {
            totalFee = fullDays * dailyMax_;
            
            if (remainingHours > 0) {
                totalFee += remainingHours * rateTier2_;
            }
        }
        
        if (member && member->isValid()) {
            totalFee *= member->getDiscount();
        }
        
        return std::round(totalFee * 100) / 100;
    }
    
    double getTypeMultiplier(VehicleType type) const {
        switch (type) {
            case VehicleType::MOTORCYCLE: return 0.5;
            case VehicleType::SUV: return 1.2;
            default: return 1.0;
        }
    }
    
    std::string serialize() const {
        std::stringstream ss;
        ss << freeMinutes_ << "," 
           << rateTier1_ << "," 
           << rateTier2_ << "," 
           << tier1ThresholdHours_ << "," 
           << dailyMax_;
        return ss.str();
    }
    
    static FeeRate deserialize(const std::string& data) {
        FeeRate f;
        std::stringstream ss(data);
        std::string token;
        
        std::getline(ss, token, ',');
        f.freeMinutes_ = std::stoi(token);
        
        std::getline(ss, token, ',');
        f.rateTier1_ = std::stod(token);
        
        std::getline(ss, token, ',');
        f.rateTier2_ = std::stod(token);
        
        std::getline(ss, token, ',');
        f.tier1ThresholdHours_ = std::stod(token);
        
        std::getline(ss, token, ',');
        f.dailyMax_ = std::stod(token);
        
        return f;
    }
    
private:
    int freeMinutes_;
    double rateTier1_;
    double rateTier2_;
    double tier1ThresholdHours_;
    double dailyMax_;
};

#endif // FEE_RATE_H
