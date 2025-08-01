#pragma once
#include <unordered_set>
#include <vector>
#include "myNode.h"
#include <memory>

using namespace std;

extern unordered_map<int, unordered_set<int>> neighborLabels;

class Variable {
private:
   map<int, shared_ptr<myNode>> list;
   int label;
   int ID;  // Represents patternNodeID
   vector<int> distanceConstrainedWith;
   unordered_set<int> labelDistanceConstrainedWith;

public:
   Variable(int ID, int label, map<int, shared_ptr<myNode>> list, vector<int> cons)
      : ID(ID), label(label), list(list), distanceConstrainedWith(cons) {}
   void setDistanceConstrainedWith(const vector<int>& cons) {
      distanceConstrainedWith = cons;
   }
   int getConstraintDegree() const {
      return distanceConstrainedWith.size();
   }
   void setList(const map<int, shared_ptr<myNode>>& newList) {
      list = newList;
   }
   int getListSize() const {
      return list.size();
   }
   void addConstraintWith(int vb) {
      distanceConstrainedWith.push_back(vb);
   }
   const vector<int>& getDistanceConstrainedWith() const {
      return distanceConstrainedWith;
   }
   map<int, shared_ptr<myNode>>& getList()  {
      return list;
   }
   int getLabel() const {
      return label;
   }
   int getID() const {
      return ID;
   }
   const unordered_set<int>& getLabelsDistanceConstrainedWith() {
      if (labelDistanceConstrainedWith.empty()) {
         labelDistanceConstrainedWith.insert(neighborLabels[label].begin(), neighborLabels[label].end());
      }
      return labelDistanceConstrainedWith;
   }
   string toString() const {
      return to_string(ID);
   }
};


class VariableCandidates {

private:
	int variableID;
	vector<int> candidates;
	
public:
	VariableCandidates(int variableID,vector<int> candidates) 
	{
		this->variableID=variableID;
		this->candidates=candidates;
	}

	int getVariableID() const {
		return variableID;
	}

	const vector<int>& getCandidates() const {
		return candidates;
	}
};