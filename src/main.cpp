
#include <fstream>
#include <string.h>
#include <chrono>
#include "errors.hpp"
#include "scanner.hpp"
#include "frontend.hh"
#include "name_analysis.hpp"
#include "ast_transform_pass.hpp"
#include "resource_analysis_pass.hpp"
#include "resource_alloc_pass.hpp"
#include "dtl_api.hpp"
#include "optimizations/optimization_passes.hpp"

/*
static void writeTokenStream(const char * inPath, const char * outPath){
	std::ifstream inStream(inPath);
	if (!inStream.good()){
		std::string msg = "Bad input stream";
		msg += inPath;
		throw new DTL::InternalError(msg.c_str());
	}
	if (outPath == nullptr){
		std::string msg = "No tokens output file given";
		throw new DTL::InternalError(msg.c_str());
	} 

	DTL::Scanner scanner(&inStream);
	if (strcmp(outPath, "--") == 0){
		scanner.outputTokens(std::cout);
	} else {
		std::ofstream outStream(outPath);
		if (!outStream.good()){
			std::string msg = "Bad output file ";
			msg += outPath;
			throw new DTL::InternalError(msg.c_str());
		}
		scanner.outputTokens(outStream);
		outStream.close();
	}
}

static DTL::ProgramNode * parse(const char * inFile){
	std::ifstream inStream(inFile);
	if (!inStream.good()){
		std::string msg = "Bad input stream ";
		msg += inFile;
		throw new DTL::InternalError(msg.c_str());
	}

	//This pointer will be set to the root of the
	// AST after parsing
	DTL::ProgramNode * root = nullptr;
    DTL::Scanner scanner(&inStream);
	DTL::Parser parser(scanner, &root);
	

	int errCode = parser.parse();
	
	if (errCode != 0){ printf("parse() errCode: %d\n", errCode); return nullptr; }

	return root;
}



*/



#include <stdio.h>
std::string FileToString(const std::string& file_)
{
  std::ifstream file(file_);
    if (!file) {
        std::cerr << "Failed to open file\n";
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();  // Read entire file into the buffer
    std::string contents = buffer.str();
    return contents;
}



int main()
{
	//auto hwStat = new DTL::AGUHardwareStat(4, 4, 5, 6, 5, 4, 9, 1, 2);
	//auto hwStat = new DTL::AGUHardwareStat(4, 4, 5, 6, 5, 4, 8, 1, 2);
	//auto hwStat = new DTL::AGUHardwareStat(3, 4, 5, 6, 5, 4, 1, 1, 2);

    auto hwStat = new DTL::AGUHardwareStat({ // (nAdd, nMult, nSUb, nPassThru) 
      {2,4,2,4},
      {2,2,1,4},
      {2,2,1,2},
      {1,1,1,2},
      {1,1,1,1},
      {0,0,0,1},
    }, 5, 6, 7, 2, 1, 2);
    hwStat->nMaxConfigs = 4;

	//hwStat->bytesCell = 2; // maxVarOutputs = 2

    std::istringstream input(FileToString("./test.dtl"));
    DTL::ProgramNode * root = nullptr;
	DTL::TransformGraph* graph;
    DTL::Scanner scanner(&input);
	//DTL::Parser parser(scanner, &root);

	DTL::Parser parser(scanner, &graph);
    //parser.set_debug_level(1);  // Turn on debugging
    int err = parser.parse();
	if (err != 0){ printf("parse() errCode: %d\n", err); return false; }
	//printf("successful parse\n");


	std::cout << graph->PrintDotGraph() << "\n";

	std::cout << "\nRTOP ORDER\n" << "\n";

	std::unordered_map<std::string, uint64_t> boundPhysAddresses;

	/*
		We do not currently allocate any shadow_pa when compiling x86,
		so we can just have a dummy address here that we pass into dependent
		kernels as arguments
	*/
	uint64_t compiled_phys_backing = 0x100; 
	// Start fresh once per run; retain every kernel's configuration below.
	std::ofstream file("regwrites_bw.out", std::ios::trunc);
	if (!file)
		throw std::runtime_error("Failed to open regwrites_bw.out");

	int x = 0;
	for (auto& node: graph->BeginReverseTopologicalOrder())
	{
		auto& kernel = node->m_Kernel;
		std::string kernel_id = kernel->GetIDString();
		std::cout <<  kernel_id << "\n";
		DTL::ProgramNode* prog = kernel->GetProgram();

		std::vector<DTL::DTLProgramArg> prog_args;
		for (auto& arg: kernel->GetArguments())
		{
			std::string argParam = arg->getName();
			assert(boundPhysAddresses.find(argParam) != boundPhysAddresses.end());
			DTL::DTLProgramArg inputArg;
			inputArg.id = argParam;
			inputArg.bound_address = boundPhysAddresses.at(argParam); 
			prog_args.push_back(inputArg);
		}

		prog->SetInputArguments(prog_args);

		auto na = DTL::NameAnalysis::build(prog);
		if (na == nullptr) {
			printf("Failed name analysis\n");
			return false;
		}

		auto ta = DTL::TypeAnalysis::build(na);
		if (ta == nullptr)
			return false;
		

		auto condInfo = ta->GetConditionalInfo();

		//root->PrintAST("out_untransform.ast");
		printf("here\n");
		

		prog = static_cast<DTL::ProgramNode*>(DTL::DTLOptimizer::OptimizeStatic(prog, DTL::DTL_OPTLEVEL::OPTMAX));
		prog->PrintAST("out_constfold.ast");
		

		prog = static_cast<DTL::ProgramNode*>(DTL::ASTTransformPass::Transform(prog, DTL_OPT_MAX));
		if (prog == nullptr)
			return false;
		prog->PreprocessArgs();
		prog->PrintAST("out.ast");


		auto ra = DTL::ResourceAnalysis::build(prog, hwStat, ta,
			DTL::CompilationContext{node->isInnerDTComposed});
		if (ra == nullptr)
		{
			//ERR("ResourceAnalysis Failed");
			return false;
		}
		ra->GetResources()->GetNeededResourceStats();
		auto rsrc_string = ra->GetResources()->toString();
			
		std::cout << rsrc_string << "\n";

		auto ralloc = DTL::ResourceAllocation::build(ra, hwStat, condInfo);
		if (ralloc == nullptr)
		{
			//ERR("ResourceAllocation failed\n");
			return false;
		}

		//ralloc->PrintControlWrites("regwrites.out", AGU_CONFIG_BASE+x*0x1000);
		//ralloc->PrintInitStateRegisters("regwrites.out", AGU_CONFIG_BASE+x*0x1000);







		/*
			Test BW equivalence
		*/
		auto byte_writes = ralloc->GetByteWrites();
		for (auto& bw: byte_writes)
		{
			file << bw.PrintString(AGU_CONFIG_BASE+x*0x1000);
		}
		
		printf("Successfully parsed %s\n", kernel_id.c_str());
		boundPhysAddresses.insert({kernel_id, compiled_phys_backing});
		compiled_phys_backing++;

		x++;
	}
	return 0;
}


/*
    



    
	
	std::cout << rsrc_string << "\n";
	return 0;
}*/
