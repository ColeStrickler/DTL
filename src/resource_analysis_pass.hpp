#ifndef RSRC_ANALYSIS_PASS_HPP
#define RSRC_ANALYSIS_PASS_HPP
#include "ast.hpp"
#include <vector>
#include <map>
#include <string>
#include <algorithm>



namespace DTL {


struct CompilationContext
{
	bool isDTCompositionBacking; // we have to write up more MMIOs if so
};


class AGUHardwareStat;

struct DTLUnitAllocation
{
	int nSubUnits;
	int nMultUnits;
	int nAddUnits;
	int nPassThrough;
};


struct DTLResources
{
	DTLResources() : ForLoopsNeeded(0), nConstsNeeded(0), nOutStatements(0), nPassThrough(0), nConstArrayNeeded(0), nConstArraySizeNeeded(0), nSubNeeded(0), \
		MetadataStreamsNeeded(0)
	{

	}

	void GetNeededResourceStats()
	{
		GetAddUnitsNeeded();
		GetPassThroughNeeded();
		GetLayersNeeded();
		GetMultUnitsNeeded();
		GetSubUnitsNeeded();
	}


	int AddUnitsNeededLayer(int layer)
	{
		int needed = 0;
		for (auto& e: LayerFuncUnitAllocations) // iterate over outstmts
		{
			needed = std::max(needed, e.second[layer].nAddUnits);
		}
		return needed;
	}


	int MultUnitsNeededLayer(int layer)
	{
		int needed = 0;
		for (auto& e: LayerFuncUnitAllocations) // iterate over outstmts
		{
			needed = std::max(needed, e.second[layer].nMultUnits);
		}
		return needed;
	}

	int PassThruUnitsNeededLayer(int layer)
	{
		int needed = 0;
		for (auto& e: LayerFuncUnitAllocations) // iterate over outstmts
		{
			needed = std::max(needed, e.second[layer].nPassThrough);
		}
		return needed;
	}

	int SubUnitsNeededLayer(int layer)
	{
		int needed = 0;
		for (auto& e: LayerFuncUnitAllocations) // iterate over outstmts
		{
			needed = std::max(needed, e.second[layer].nSubUnits);
		}
		return needed;
	}



	int GetSubUnitsNeeded()
	{
		int sub_needed = 0;
		for (auto& e: LayerFuncUnitAllocations)
		{
			for (auto& l : e.second)
			{
				const DTLUnitAllocation& alloc_layer = l.second;
				int sub = alloc_layer.nSubUnits;
				sub_needed = std::max(sub_needed, sub);
			}
		}
		nSubNeeded = sub_needed;
		return nSubNeeded;
	}

	int GetPassThroughNeeded()
	{
		int pass_needed = 0;
		for (auto& e: LayerFuncUnitAllocations)
		{
			for (auto& l : e.second)
			{
				const DTLUnitAllocation& alloc_layer = l.second;
				int pass = alloc_layer.nPassThrough;
				pass_needed = std::max(pass_needed, pass);
			}
		}
		nPassThrough = pass_needed;
		return nPassThrough;
	}

	int GetLayersNeeded()
	{
		int layers_needed = 0;
		for (auto& e: LayerFuncUnitAllocations)
			layers_needed = std::max(layers_needed, static_cast<int>(e.second.size())); // compile time cast
		nLayersNeeded = layers_needed;
		return layers_needed;
	}

	int GetMultUnitsNeeded()
	{
		int mult_needed = 0;
		for (auto& e: LayerFuncUnitAllocations)
		{
			for (auto& l : e.second)
			{
				const DTLUnitAllocation& alloc_layer = l.second;
				int mult = alloc_layer.nMultUnits;
				mult_needed = std::max(mult_needed, mult);
			}
		}
		nMultNeeded = mult_needed;
		return nMultNeeded;
	}


	/*
	
	
	*/
	int GetAddUnitsNeeded()
	{
		int add_needed = 0;
		for (auto& e: LayerFuncUnitAllocations)
		{
			for (auto& l : e.second)
			{
				const DTLUnitAllocation& alloc_layer = l.second;
				int add = alloc_layer.nAddUnits;
				add_needed = std::max(add_needed, add);
			}
		}
		nAddNeeded = add_needed;
		return nAddNeeded;
	}


	std::string toString()
	{
		std::string ret;
		ret += "ForLoopsNeeded: " + std::to_string(ForLoopsNeeded) + ", ";
		ret += "Layers Needed: " + std::to_string(GetLayersNeeded()) + ", ";
		ret += "nConstsNeeded: " + std::to_string(nConstsNeeded) + ", ";
		ret += "nConstArrayNeeded: " + std::to_string(nConstArrayNeeded) + ", ";
		ret += "nConstArraySizeNeeded: " + std::to_string(nConstArraySizeNeeded) + ", ";
		ret += "nOutStatements: " + std::to_string(nOutStatements) + ", ";
		

		for (auto& e: LayerFuncUnitAllocations)
		{
			// e.first = outStatement#
			// l.first = layer#
			ret += "\n-------------------------------------------------\n";
			for (auto& l: e.second)
			{
				const DTLUnitAllocation& alloc_layer = l.second;
				int mult = alloc_layer.nMultUnits;
				int add = alloc_layer.nAddUnits;
				int pass = alloc_layer.nPassThrough;
				int sub = alloc_layer.nSubUnits;
				auto mult_units = std::to_string(mult);
				auto add_units = std::to_string(add);
				auto pass_thru = std::to_string(pass);
				auto sub_units = std::to_string(sub);
				ret += "Layer " + std::to_string(l.first) + ", OutStatement" + std::to_string(e.first) + ": MultUnits(" + mult_units +\
				 ") AddUnits(" + add_units + ")" + " PassThrough(" + pass_thru + ")" + " SubUnits(" + sub_units + ")\n";

			}
		}
		return ret;
	}



	int CurrentOutStatement() {return nOutStatements;};
	int MetadataStreamsNeeded;
	int ForLoopsNeeded;
	int nConstsNeeded;
	int nOutStatements;
	int nLayersNeeded;
	int nSubNeeded;
	int nMultNeeded;
	int nAddNeeded;
	int nPassThrough;
	int nConstArrayNeeded;
	int nConstArraySizeNeeded;
	std::map<int, std::map<int, DTLUnitAllocation>> LayerFuncUnitAllocations;
};

    
class ResourceAnalysis{
public:
	static ResourceAnalysis * build(ProgramNode * astIn, AGUHardwareStat* hwstat, TypeAnalysis* ta, CompilationContext ctx) {
		ResourceAnalysis * resourceAnalysis = new ResourceAnalysis;
		if (!resourceAnalysis) return nullptr;
		
		resourceAnalysis->compileContext = ctx;
		resourceAnalysis->hwStat = hwstat;
		resourceAnalysis->ta = ta;
		astIn->resourceAnalysis(resourceAnalysis, 0);
		resourceAnalysis->ast = astIn;
		
		resourceAnalysis->GetResources()->GetLayersNeeded(); // must be computed
		
		return resourceAnalysis;

	}
	int constReg = 0;
	int constRegArray = 0;

	bool IsDTComposedInner() const {return compileContext.isDTCompositionBacking;}
	//bool IsDTComposedOuter() const {return compileContext.isDTCompositionUpstream;}


	void RegMapConst(std::string node_name, ResourceAnalysis* ra, int value)
	{
		//printf("Regmappingconst %d\n", value);
		ra->ConstRegMapping.insert(std::make_pair(node_name,constReg));
		ra->ReverseConstRegMapping.insert(std::make_pair(constReg, node_name));
		ra->ConstValueMap.insert(std::make_pair(constReg, value));
		constReg++;
	}

	void RegMapConstArray(std::string node_name, ResourceAnalysis* ra)
	{
		ra->ConstArrayRegMapping.insert(std::make_pair(node_name, constRegArray));
		ra->ReverseConstArrayRegMapping.insert(std::make_pair(constRegArray, node_name));
		//ra->ConstValueMap.insert(std::make_pair(constReg, value));
		constRegArray++;
	}

	int GetConstArrayRegOffset() const;

	

	int GetConstArrayRegMapping(std::string node_name);
	

	int GetConstArrayRegRoutingIndex(std::string node_name) 
	{
		int local = GetConstArrayRegMapping(node_name);
		assert(local != -1);
		return local + GetConstArrayRegOffset();
	}

	/*
		Returns -1 on failure;
	*/
	int GetConstRegMapping(std::string node_name)
	{
		auto it = ConstRegMapping.find(node_name);
		if (it != ConstRegMapping.end())
			return it->second;
		return -1;
	}

	std::string RegMappingGetConst(int reg)
	{
		auto it = ReverseConstRegMapping.find(reg);
		if (it != ReverseConstRegMapping.end())
			return it->second;
		return "";
	}


	std::unordered_map<int, std::string> ReverseConstRegMapping; // Register assignments for Constants
	std::unordered_map<std::string, int> ConstRegMapping; // Register assignments for Constants
	std::unordered_map<int, int> ConstValueMap;

	std::unordered_map<int, std::string> ReverseConstArrayRegMapping; // Register assignments for ConstArray
	std::unordered_map<std::string, int> ConstArrayRegMapping; // Register assignments for ConstArray
	//std::unordered_map<int, int> ConstValueMap;
	std::unordered_map<int, int> ConstArrayRegIndexBinding;



	ProgramNode * ast;
	void UseMetadataStream()	{ResourcesNeeded->MetadataStreamsNeeded++;}
	void UseForLoopRegister() 	{ResourcesNeeded->ForLoopsNeeded++;}
	void UseNewConst() 			{ResourcesNeeded->nConstsNeeded++;}
	void UseNewOutStatement()	{ResourcesNeeded->nOutStatements++;}
	void UseNewAddUnitLayer(int layer) {
		ResourcesNeeded->LayerFuncUnitAllocations[ResourcesNeeded->CurrentOutStatement()][currOutStmtDepth-1-layer].nAddUnits++;
	}
	void UseNewMultUnitLayer(int layer) {
		ResourcesNeeded->LayerFuncUnitAllocations[ResourcesNeeded->CurrentOutStatement()][currOutStmtDepth-1-layer].nMultUnits++;
	}

	void UseNewSubUnitLayer(int layer) {
		ResourcesNeeded->LayerFuncUnitAllocations[ResourcesNeeded->CurrentOutStatement()][currOutStmtDepth-1-layer].nSubUnits++;
	}
	
	void UseNewPassThroughLayer(int layer) {
		ResourcesNeeded->LayerFuncUnitAllocations[ResourcesNeeded->CurrentOutStatement()][currOutStmtDepth-1-layer].nPassThrough++;
		//printf("layer %d, npassthrough %d\n", layer, ResourcesNeeded->LayerFuncUnitAllocations[ResourcesNeeded->CurrentOutStatement()][layer].nPassThrough);
	}

	void UseNewConstArray(int size)
	{
		ResourcesNeeded->nConstArrayNeeded++;
		ResourcesNeeded->nConstArraySizeNeeded = std::max(size, ResourcesNeeded->nConstArraySizeNeeded);
	}

	DTLResources* GetResources() const {return ResourcesNeeded;}

	const DTL::DataType* GetNodeType(const ASTNode* node) const {return  ta->nodeType(node);}

	int currOutStmtDepth;
private:
	DTLResources* ResourcesNeeded;
	AGUHardwareStat* hwStat;
	TypeAnalysis* ta;
	CompilationContext compileContext;
	


	ResourceAnalysis() : ResourcesNeeded(new DTLResources())
	{

	}
};





}

#endif