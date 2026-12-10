//===-- main.cpp ----------------------------------------------------------===//
//
// symscan - ShardScript SymbolBuilder AST scanner, built on Clang libTooling.
//
// Scans C++ source files of ShardScript libraries for shard::SymbolBuilder
// DSL chains (including branching chains, template/lambda helpers, and
// cross-TU symbol attachments) and writes all found symbol definitions into
// a JSON file.
//
// Usage:
//   symscan -o symbols.json <source1.cpp> <source2.cpp> ... -- <compile flags>
//   symscan -p <compile_commands_dir> -o symbols.json <source1.cpp> ...
//
//===----------------------------------------------------------------------===//

#include "AstScanner.hpp"
#include "SymbolModel.hpp"

#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Parse/ParseAST.h"
#include "clang/Tooling/CommonOptionsParser.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/InitLLVM.h"
#include "llvm/Support/raw_ostream.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <memory>
#include <set>
#include <string>
#include <vector>

using namespace clang;

static llvm::cl::OptionCategory ToolCategory("symscan options");

static llvm::cl::opt<std::string> OutputPath(
	"o",
	llvm::cl::desc("Output JSON file path (use '-' for stdout, default: symbols.json)"),
	llvm::cl::init("symbols.json"),
	llvm::cl::cat(ToolCategory));

static llvm::cl::list<std::string> SourcePrefixes(
	"source-prefix",
	llvm::cl::desc("Only scan functions defined under these path prefixes"),
	llvm::cl::CommaSeparated,
	llvm::cl::cat(ToolCategory));

static llvm::cl::opt<bool> FlatOutput(
	"flat",
	llvm::cl::desc("Emit a flat symbols list with parent_id/children_ids instead of a nested tree"),
	llvm::cl::init(false),
	llvm::cl::cat(ToolCategory));

static llvm::cl::opt<bool> CompactJson(
	"compact",
	llvm::cl::desc("Emit compact single-line JSON instead of pretty-printed JSON"),
	llvm::cl::init(false),
	llvm::cl::cat(ToolCategory));

class SymscanAction : public FrontendAction
{
public:
	SymscanAction(
		symscan::SymbolDatabase& db,
		std::set<std::string>& visitedNonHelperFuncs,
		const std::vector<std::string>& sourcePrefixes)
		: m_db(db)
		, m_visitedNonHelperFuncs(visitedNonHelperFuncs)
		, m_sourcePrefixes(sourcePrefixes)
	{
	}

	std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance&, llvm::StringRef) override
	{
		return symscan::make_symscan_consumer(m_db, m_visitedNonHelperFuncs, m_sourcePrefixes);
	}

	bool usesPreprocessorOnly() const override { return false; }

	void ExecuteAction() override
	{
		CompilerInstance& CI = getCompilerInstance();
		CI.setASTConsumer(CreateASTConsumer(CI, getCurrentFile()));
		if (!CI.hasASTConsumer())
			return;

		CI.createASTContext();
		CI.createSema(TU_Complete, nullptr);
		ParseAST(CI.getSema());
	}

private:
	symscan::SymbolDatabase& m_db;
	std::set<std::string>& m_visitedNonHelperFuncs;
	const std::vector<std::string>& m_sourcePrefixes;
};

class SymscanActionFactory : public tooling::FrontendActionFactory
{
public:
	SymscanActionFactory(
		symscan::SymbolDatabase& db,
		std::set<std::string>& visitedNonHelperFuncs,
		const std::vector<std::string>& sourcePrefixes)
		: m_db(db)
		, m_visitedNonHelperFuncs(visitedNonHelperFuncs)
		, m_sourcePrefixes(sourcePrefixes)
	{
	}

	std::unique_ptr<FrontendAction> create() override
	{
		return std::make_unique<SymscanAction>(m_db, m_visitedNonHelperFuncs, m_sourcePrefixes);
	}

private:
	symscan::SymbolDatabase& m_db;
	std::set<std::string>& m_visitedNonHelperFuncs;
	const std::vector<std::string>& m_sourcePrefixes;
};

int main(int argc, const char** argv)
{
	llvm::InitLLVM Init(argc, argv);

	auto Parser = tooling::CommonOptionsParser::create(argc, argv, ToolCategory);
	if (!Parser)
	{
		llvm::errs() << Parser.takeError();
		return 1;
	}

	symscan::SymbolDatabase db;
	std::set<std::string> visitedNonHelperFuncs;
	std::vector<std::string> prefixes(SourcePrefixes.begin(), SourcePrefixes.end());

	tooling::ClangTool Tool(Parser->getCompilations(), Parser->getSourcePathList());
	SymscanActionFactory Factory(db, visitedNonHelperFuncs, prefixes);

	const int runResult = Tool.run(&Factory);
	if (runResult != 0)
		return runResult;

	db.finalize();

	const nlohmann::json jsonOut = db.to_json(FlatOutput);
	const std::string dumped = jsonOut.dump(CompactJson ? -1 : 2);

	if (OutputPath == "-")
	{
		llvm::outs() << dumped << "\n";
	}
	else
	{
		std::ofstream out(OutputPath, std::ios::binary | std::ios::trunc);
		if (!out)
		{
			llvm::errs() << "symscan: failed to open output file: " << OutputPath << "\n";
			return 1;
		}
		out << dumped << "\n";
		if (!out.good())
		{
			llvm::errs() << "symscan: failed writing output file: " << OutputPath << "\n";
			return 1;
		}
		llvm::outs() << "symscan: wrote " << jsonOut["summary"].value("total_symbols", 0)
		             << " symbols to " << OutputPath << "\n";
	}

	return 0;
}
