/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Backend
 * File......: llvm.hpp
 *
 */

#ifndef LLVM_HPP
#define LLVM_HPP

#include "ast.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

class LLVM
{
public:
   LLVM();
   ~LLVM();

   /* ---------------------------------------------------------------------------------------------
      Code generation
      --------------------------------------------------------------------------------------------- */

   bool generate( const PROGRAM &program, std::string &error, bool libraryModule = false,
                  const LOCATION &location = {}, const SOURCE_LINE &sourceLine = {}, bool sharedModule = false );

   /* ---------------------------------------------------------------------------------------------
      Output
      --------------------------------------------------------------------------------------------- */

   std::string ir() const;
   bool writeIR( const std::string &path, std::string &error ) const;
   bool writeObject( const std::string &path, std::string &error ) const;

private:
   struct IMPL;
   std::unique_ptr<IMPL> m_impl;
};

/* An object with embedded files (.rmk images), which programs reach through resourceFind() */
bool llvmResources( const std::vector<std::string> &files, const std::string &path, std::string &error );

#endif /* LLVM_HPP */
