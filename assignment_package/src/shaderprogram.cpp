#include "shaderprogram.h"
#include <QFile>
#include <QStringBuilder>
#include <iostream>
#include <exception>
#include <QDir>


ShaderProgram::ShaderProgram(OpenGLContext *context)
    : vertShader(), fragShader(), prog(),
      context(context), m_isReloading(true)
{}

void ShaderProgram::destroy() {
    context->glDeleteProgram(prog);
    context->glDeleteShader(vertShader);
    context->glDeleteShader(fragShader);
    m_attribs.clear();
    m_unifs.clear();
}

void ShaderProgram::create(const char *vertfile, const char *fragfile)
{
    // Allocate space on our GPU for a vertex shader and a fragment shader and a shader program to manage the two
    vertShader = context->glCreateShader(GL_VERTEX_SHADER);
    fragShader = context->glCreateShader(GL_FRAGMENT_SHADER);
    prog = context->glCreateProgram();
    // Get the body of text stored in our two .glsl files
    QString qVertSource = qTextFileRead(vertfile);
    QString qFragSource = qTextFileRead(fragfile);

    char* vertSource = new char[qVertSource.size()+1];
    strcpy(vertSource, qVertSource.toStdString().c_str());
    char* fragSource = new char[qFragSource.size()+1];
    strcpy(fragSource, qFragSource.toStdString().c_str());

    // Send the shader text to OpenGL and store it in the shaders specified by the handles vertShader and fragShader
    context->glShaderSource(vertShader, 1, (const char**)&vertSource, 0);
    context->glShaderSource(fragShader, 1, (const char**)&fragSource, 0);
    // Tell OpenGL to compile the shader text stored above
    context->glCompileShader(vertShader);
    context->glCompileShader(fragShader);
    // Check if everything compiled OK
    GLint compiled;
    context->glGetShaderiv(vertShader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        printShaderInfoLog(vertShader);
    }
    context->glGetShaderiv(fragShader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        printShaderInfoLog(fragShader);
    }

    // Tell prog that it manages these particular vertex and fragment shaders
    context->glAttachShader(prog, vertShader);
    context->glAttachShader(prog, fragShader);
    context->glLinkProgram(prog);

    // Check for linking success
    GLint linked;
    context->glGetProgramiv(prog, GL_LINK_STATUS, &linked);
    if (!linked) {
        printLinkInfoLog(prog);
    }

    parseShaderSourceForVariables(vertSource, fragSource);
    delete[] vertSource;
    delete[] fragSource;

}

// This function examines each line of the vertex and fragment shader source
// code for lines that begin with "uniform" or "in", then creates a CPU-side
// handle for that uniform or attribute variable.
void ShaderProgram::parseShaderSourceForVariables(char *vertSource, char *fragSource) {
    QString vs(vertSource);
    QString fs(fragSource);

    // Parse the uniforms and ins of the vertex shader
    QStringList vs_list = vs.split("\n", Qt::SkipEmptyParts);
    for(QString &line : vs_list) {
        QStringList sub = line.split(" ", Qt::SkipEmptyParts);
        if(sub[0] == "uniform") {
            this->addUniform(sub[2].left(sub[2].indexOf(";")).toStdString().c_str());
        }
        if(sub[0] == "in") {
            this->addAttrib(sub[2].left(sub[2].indexOf(";")).toStdString().c_str());
        }
    }
    // Parse the uniforms of the fragment shader
    QStringList fs_list = fs.split("\n", Qt::SkipEmptyParts);
    for(QString &line : fs_list) {
        QStringList sub = line.split(" ", Qt::SkipEmptyParts);
        if(sub[0] == "uniform") {
            this->addUniform(sub[2].left(sub[2].indexOf(";")).toStdString().c_str());
        }
    }
}

void ShaderProgram::useMe() {
    context->glUseProgram(prog);
}

void ShaderProgram::setUnifMat4(std::string name, const glm::mat4 &m) {
    useMe();
    try {
        int handle = m_unifs.at(name);
        if(handle != -1) {
            context->glUniformMatrix4fv(handle, 1, GL_FALSE, &m[0][0]);
        }
    }
    catch(std::out_of_range &e) {
        //std::cout << "Error: could not find shader variable with name " << name << std::endl;
    }
}
void ShaderProgram::setUnifVec2(std::string name, const glm::vec2 &v) {
    useMe();
    try {
        int handle = m_unifs.at(name);
        if(handle != -1) {
            context->glUniform2fv(handle, 1, &v[0]);
        }
    }
    catch(std::out_of_range &e) {
        //std::cout << "Error: could not find shader variable with name " << name << std::endl;
    }
}
void ShaderProgram::setUnifVec3(std::string name, const glm::vec3 &v) {
    useMe();
    try {
        int handle = m_unifs.at(name);
        if(handle != -1) {
            context->glUniform3fv(handle, 1, &v[0]);
        }
    }
    catch(std::out_of_range &e) {
        //std::cout << "Error: could not find shader variable with name " << name << std::endl;
    }
}
void ShaderProgram::setUnifVec4(std::string name, const glm::vec4 &v) {
    useMe();
    try {
        int handle = m_unifs.at(name);
        if(handle != -1) {
            context->glUniform4fv(handle, 1, &v[0]);
        }
    }
    catch(std::out_of_range &e) {
        //std::cout << "Error: could not find shader variable with name " << name << std::endl;
    }
}
void ShaderProgram::setUnifFloat(std::string name, float f) {
    useMe();
    try {
        int handle = m_unifs.at(name);
        if(handle != -1) {
            context->glUniform1f(handle, f);
        }
    }
    catch(std::out_of_range &e) {
        //std::cout << "Error: could not find shader variable with name " << name << std::endl;
    }
}
void ShaderProgram::setUnifInt(std::string name, int i) {
    useMe();
    try {
        int handle = m_unifs.at(name);
        if(handle != -1) {
            context->glUniform1i(handle, i);
        }
    }
    catch(std::out_of_range &e) {
        //std::cout << "Error: could not find shader variable with name " << name << std::endl;
    }
}
void ShaderProgram::setUnifArrayInt(std::string name, int offset, int i) {
    useMe();
    try {
        int handle = m_unifs.at(name);
        if(handle != -1) {
            context->glUniform1i(handle + offset, i);
        }
    }
    catch(std::out_of_range &e) {
        //std::cout << "Error: could not find shader variable with name " << name << std::endl;
    }
}


//This function, as its name implies, uses the passed in GL widget
void ShaderProgram::draw(Drawable &d) {
    if(d.elemCount(INDEX) < 0) {
        throw std::invalid_argument(
                    "Attempting to draw a Drawable that has not initialized its count variable! Remember to set it to the length of your index array in create()."
                    );
    }
    useMe();
    context->printGLErrorLog();

    // HERE IS WHERE HOTBAR WORKS!!! THE 4 IS HARDCODED SHOULD BE texture handle
    context->glActiveTexture(GL_TEXTURE0); // Activate texture unit 0
    context->printGLErrorLog();
    context->glBindTexture(GL_TEXTURE_2D, 4);   // This must be the actual texture used
    context->printGLErrorLog();
    context->glUniform1i(context->glGetUniformLocation(prog, "textureSampler"), 0);

    int handle;
    if ((handle = m_attribs["vs_Pos"]) != -1 && d.bindBuffer(POSITION)) {
        context->glEnableVertexAttribArray(handle);
        context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 0, nullptr);
    }

    if ((handle = m_attribs["vs_Nor"]) != -1 && d.bindBuffer(NORMAL)) {
        context->glEnableVertexAttribArray(handle);
        context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 0, nullptr);
    }

    if ((handle = m_attribs["vs_UV"]) != -1 && d.bindBuffer(UV)) { // NEW
        context->glEnableVertexAttribArray(handle);
        context->glVertexAttribPointer(handle, 2, GL_FLOAT, false, 0, nullptr);
    }
    // Bind the index buffer and then draw shapes from it.
    // This invokes the shader program, which accesses the vertex buffers.
    d.bindBuffer(INDEX);
    context->glDrawElements(d.drawMode(), d.elemCount(INDEX), GL_UNSIGNED_INT, 0);

    if (m_attribs["vs_Pos"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_Pos"]);
    if (m_attribs["vs_Nor"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_Nor"]);
    if (m_attribs["vs_UV"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_UV"]); // NEW

    context->printGLErrorLog();
}

void ShaderProgram::drawInterleaved(Drawable &d, bool isOpaque) {
    context->printGLErrorLog();
    BufferType bufInter = isOpaque ? INTERLEAVED_OPAQUE: INTERLEAVED_TRANS;
    BufferType bufIdx = isOpaque ? INDEX_OPAQUE: INDEX_TRANS;
    // BufferType bufIdx = INDEX;
    if(d.elemCount(bufIdx) < 0) {
        throw std::invalid_argument(
            "Attempting to draw a Drawable that has not initialized its count variable! Remember to set it to the length of your index array in create()."
            );
    }
    // useMe();
    context->printGLErrorLog();

    // context->glActiveTexture(GL_TEXTURE0); // Activate texture unit 0
    // context->printGLErrorLog();
    // context->glBindTexture(GL_TEXTURE_2D, m_textureHandle);   // This must be the actual texture used
    // context->printGLErrorLog();
    // context->glUniform1i(context->glGetUniformLocation(prog, "textureSampler"), 0);

    context->printGLErrorLog();
    d.bindBuffer(bufInter);
    context->printGLErrorLog();
    int handle;
    if ((handle = m_attribs["vs_Pos"]) != -1) {
        context->glEnableVertexAttribArray(handle);
        context->printGLErrorLog();
        context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 3 * sizeof(glm::vec4), (void*)0);
        context->printGLErrorLog();
    }

    if ((handle = m_attribs["vs_UV"]) != -1) {// NEW
        context->glEnableVertexAttribArray(handle);
        context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 3 * sizeof(glm::vec4), (void*)(sizeof(glm::vec4)));
        context->printGLErrorLog();
    }

    if ((handle = m_attribs["vs_Nor"]) != -1) {
        context->glEnableVertexAttribArray(handle);
        context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 3 * sizeof(glm::vec4), (void*)(2 * sizeof(glm::vec4)));
        context->printGLErrorLog();
    }

    // Bind the index buffer and then draw shapes from it.
    // This invokes the shader program, which accesses the vertex buffers.
    d.bindBuffer(bufIdx);
    // //std::cout << "index count: " << d.elemCount(INDEX) << std::endl;
    if (d.elemCount(bufIdx) > 0) {
        if (isOpaque) {
            context->glDrawElements(d.drawMode(), d.elemCount(bufIdx), GL_UNSIGNED_INT, 0);
        } else {
            context->glDrawElements(d.drawMode(), d.elemCount(bufIdx), GL_UNSIGNED_INT, 0);
        }
    }
    context->printGLErrorLog();

    if (m_attribs["vs_Pos"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_Pos"]);
    if (m_attribs["vs_Nor"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_Nor"]);
    if (m_attribs["vs_UV"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_UV"]); // NEW

    context->printGLErrorLog();
}

void ShaderProgram::drawInstanced(InstancedDrawable &d) {
    context->printGLErrorLog();
    BufferType bufInter = INSTANCED_OPAQUE;
    BufferType bufIdx = INSTANCED_INDEX;
    if(d.elemCount(bufIdx) < 0) {
        throw std::invalid_argument(
                    "Attempting to draw a Drawable that has not initialized its count variable! Remember to set it to the length of your index array in create()."
                    );
    }
    // useMe();

    // // context->glActiveTexture(GL_TEXTURE1); // Activate texture unit 0
    // // context->printGLErrorLog();
    // // context->glBindTexture(GL_TEXTURE_2D, m_textureHandle);   // This must be the actual texture used
    // // context->printGLErrorLog();
    // // context->glUniform1i(context->glGetUniformLocation(prog, "textureSampler"), 1);

    // context->printGLErrorLog();
    // d.bindBuffer(bufInter);
    // context->printGLErrorLog();
    // int handle;
    // if ((handle = m_attribs["vs_Pos"]) != -1) {
    //     context->glEnableVertexAttribArray(handle);
    //     context->printGLErrorLog();
    //     context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 3 * sizeof(glm::vec4), (void*)0);
    //     context->printGLErrorLog();
    // }

    // if ((handle = m_attribs["vs_UVInstanced"]) != -1) {// NEW
    //     context->glEnableVertexAttribArray(handle);
    //     context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 3 * sizeof(glm::vec4), (void*)(sizeof(glm::vec4)));
    //     context->printGLErrorLog();
    // }

    // if ((handle = m_attribs["vs_Nor"]) != -1) {
    //     context->glEnableVertexAttribArray(handle);
    //     context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 3 * sizeof(glm::vec4), (void*)(2 * sizeof(glm::vec4)));
    //     context->printGLErrorLog();
    // }

    // if ((handle = m_attribs["vs_OffsetInstanced"]) != -1 && d.bindBuffer(INSTANCED_OFFSET)) {
    //     context->glEnableVertexAttribArray(handle);
    //     context->glVertexAttribPointer(handle, 3, GL_FLOAT, false, 0, nullptr);
    //     context->glVertexAttribDivisor(handle, 1);
    // }

    // // if ((handle = m_attribs["vs_Pos"]) != -1 && d.bindBuffer(POSITION)) {
    // //     context->glEnableVertexAttribArray(handle);
    // //     context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 0, nullptr);
    // //     context->glVertexAttribDivisor(handle, 0);
    // // }

    // // if ((handle = m_attribs["vs_Nor"]) != -1 && d.bindBuffer(NORMAL)) {
    // //     context->glEnableVertexAttribArray(handle);
    // //     context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 0, nullptr);
    // //     context->glVertexAttribDivisor(handle, 0);
    // // }

    // // if ((handle = m_attribs["vs_UVInstanced"]) != -1 && d.bindBuffer(UV)) {
    // //     context->glEnableVertexAttribArray(handle);
    // //     context->glVertexAttribPointer(handle, 3, GL_FLOAT, false, 0, nullptr);
    // //     context->glVertexAttribDivisor(handle, 1);
    // // }

    // // if ((handle = m_attribs["vs_OffsetInstanced"]) != -1 && d.bindBuffer(INSTANCED_OFFSET)) {
    // //     context->glEnableVertexAttribArray(handle);
    // //     context->glVertexAttribPointer(handle, 3, GL_FLOAT, false, 0, nullptr);
    // //     context->glVertexAttribDivisor(handle, 1);
    // // }

    // // Bind the index buffer and then draw shapes from it.
    // // This invokes the shader program, which accesses the vertex buffers.
    // d.bindBuffer(bufIdx);
    // context->glDrawElementsInstanced(d.drawMode(), d.elemCount(bufIdx), GL_UNSIGNED_INT, 0, d.instanceCount());

    // if (m_attribs["vs_Pos"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_Pos"]);
    // if (m_attribs["vs_Nor"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_Nor"]);
    // if (m_attribs["vs_UVInstanced"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_UVInstanced"]);
    // if (m_attribs["vs_OffsetInstanced"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_OffsetInstanced"]);

    // context->printGLErrorLog();


    useMe();

<<<<<<< HEAD
    // 1. Bind STATIC VBO for position/normal/UV
    d.bindBuffer(bufInter); // Your static mesh buffer
=======
    // there are instances: std::cout << "Elem count: " << d.elemCount(INDEX_OPAQUE) << ", Instance count: " << d.instanceCount() << std::endl;

    // context->glActiveTexture(GL_TEXTURE1); // Activate texture unit 0
    // context->printGLErrorLog();
    // context->glBindTexture(GL_TEXTURE_2D, m_textureHandle);   // This must be the actual texture used
    // context->printGLErrorLog();
    // context->glUniform1i(context->glGetUniformLocation(prog, "textureSampler"), 1);
>>>>>>> ff1fe939fd2a162d28205210b07be1f4c662a94a

    int handle;
    if ((handle = m_attribs["vs_Pos"]) != -1) {
        context->glEnableVertexAttribArray(handle);
        context->printGLErrorLog();
        context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 3 * sizeof(glm::vec4), (void*)0);
        context->printGLErrorLog();
    }

    if ((handle = m_attribs["vs_UVInstanced"]) != -1) {// NEW
        context->glEnableVertexAttribArray(handle);
        context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 3 * sizeof(glm::vec4), (void*)(sizeof(glm::vec4)));
        context->printGLErrorLog();
    }

    if ((handle = m_attribs["vs_Nor"]) != -1) {
        context->glEnableVertexAttribArray(handle);
        context->glVertexAttribPointer(handle, 4, GL_FLOAT, false, 3 * sizeof(glm::vec4), (void*)(2 * sizeof(glm::vec4)));
        context->printGLErrorLog();
    }

    // Make sure these have divisor = 0
    context->glVertexAttribDivisor(m_attribs["vs_Pos"], 0);
    context->glVertexAttribDivisor(m_attribs["vs_Nor"], 0);
    context->glVertexAttribDivisor(m_attribs["vs_UVInstanced"], 0);


    // 2. Bind INSTANCE VBO for per-instance data
    if ((handle = m_attribs["vs_OffsetInstanced"]) != -1 && d.bindBuffer(INSTANCED_OFFSET)) {
        context->glEnableVertexAttribArray(handle);
        context->glVertexAttribPointer(handle, 3, GL_FLOAT, false, sizeof(glm::vec3), nullptr);
        context->glVertexAttribDivisor(handle, 0); // Important: advance once per instance
    }

    // 3. Bind INDEX buffer
    d.bindBuffer(bufIdx);

    // 4. Draw
    context->glDrawElementsInstanced(d.drawMode(), d.elemCount(bufIdx), GL_UNSIGNED_INT, 0, d.instanceCount());

    // 5. Cleanup
    if (m_attribs["vs_Pos"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_Pos"]);
    if (m_attribs["vs_Nor"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_Nor"]);
<<<<<<< HEAD
    if (m_attribs["vs_UVInstanced"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_UVInstanced"]);
    if (m_attribs["vs_OffsetInstanced"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_OffsetInstanced"]);
=======
    if (m_attribs["vs_UV"] != -1) context->glDisableVertexAttribArray(m_attribs["vs_UV"]);
    if (m_attribs["vs_OffsetInstanced"] != -1) {
        context->glDisableVertexAttribArray(m_attribs["vs_OffsetInstanced"]);
        context->glVertexAttribDivisor(m_attribs["vs_OffsetInstanced"], 0);
    }

    context->printGLErrorLog();
>>>>>>> ff1fe939fd2a162d28205210b07be1f4c662a94a
}

char* ShaderProgram::textFileRead(const char* fileName) {
    char* text = nullptr;

    if (fileName != NULL) {
        FILE *file = fopen(fileName, "rt");

        if (file != NULL) {
            fseek(file, 0, SEEK_END);
            int count = ftell(file);
            rewind(file);

            if (count > 0) {
                text = (char*)malloc(sizeof(char) * (count + 1));
                count = fread(text, sizeof(char), count, file);
                text[count] = '\0';	//cap off the string with a terminal symbol, fixed by Cory
            }
            fclose(file);
        }
    }
    return text;
}

QString ShaderProgram::qTextFileRead(const char *fileName)
{
    QString text;
    QFile file(fileName);
    if(file.open(QFile::ReadOnly))
    {
        QTextStream in(&file);
        text = in.readAll();
        text.append('\0');
    }
    return text;
}

void ShaderProgram::printShaderInfoLog(int shader)
{
    int infoLogLen = 0;
    int charsWritten = 0;
    GLchar *infoLog;

    context->glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLogLen);

    // should additionally check for OpenGL errors here

    if (infoLogLen > 0)
    {
        infoLog = new GLchar[infoLogLen];
        // error check for fail to allocate memory omitted
        context->glGetShaderInfoLog(shader,infoLogLen, &charsWritten, infoLog);
        qDebug() << "ShaderInfoLog:" << "\n" << infoLog << "\n";
        delete [] infoLog;
    }

    // should additionally check for OpenGL errors here
}

void ShaderProgram::printLinkInfoLog(int prog)
{
    int infoLogLen = 0;
    int charsWritten = 0;
    GLchar *infoLog;

    context->glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &infoLogLen);

    // should additionally check for OpenGL errors here

    if (infoLogLen > 0) {
        infoLog = new GLchar[infoLogLen];
        // error check for fail to allocate memory omitted
        context->glGetProgramInfoLog(prog, infoLogLen, &charsWritten, infoLog);
        qDebug() << "LinkInfoLog:" << "\n" << infoLog << "\n";
        delete [] infoLog;
    }
}
