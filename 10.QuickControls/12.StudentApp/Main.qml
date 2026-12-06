import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
ApplicationWindow {
    id: window
    width: 800
    height: 600
    minimumWidth: 200
    minimumHeight: 250
    visible: true
    title: qsTr("Student App")
    color:"#F3F5F9"
    header:Rectangle{
        height:65
        color:"#263A63"
        Text{
            text:"ITI Student App"
            color:"white"
            font.pixelSize:25
            font.bold:true
            anchors.centerIn:parent
        }
    }

    footer:TabBar{
        id:tabBar
        currentIndex:swipeView.currentIndex
         onCurrentIndexChanged:{
            swipeView.currentIndex=currentIndex
        }

        TabButton{
            text:"Home"

        }
        TabButton{
            text:"Courses"
        }
        TabButton{
            text:"Profile"
        }
    }

    SwipeView{
        id:swipeView
        anchors.fill:parent
        currentIndex:0

        //Page 1 : HOME
        Page{
            background:Rectangle{
                color:"#F3F5F6"
            }
            ColumnLayout{
                anchors.centerIn:parent
                spacing:30

            Label{
                text:"WELCOME"
                font.pixelSize:30
                font.bold:true
                color:"#263A63"
                Layout.alignment:Qt.AlignHCenter
            }

            Label{
                text:"Welcome to Student App !"
                font.pixelSize:20
                color:"#555555"
                Layout.alignment:Qt.AlignHCenter
            }

            Label{
                text:"Learn something new today."
                font.pixelSize:18
                color:"#888888"
                font.italic:true
                Layout.alignment:Qt.AlignHCenter
            }

            Button{
                text:"Get Started"
                Layout.alignment:Qt.AlignHCenter
                highlighted:true
                onClicked:{
                    swipeView.currentIndex=1
                }
            }
        }
    }
        // Page 2 : Courses
        Page{
            background:Rectangle{
                color:"#F3F5F9"
            }
            ColumnLayout{
                anchors.fill:parent
                anchors.margins:25
                spacing:20
                Label{
                    text:"My Courses"
                    font.pixelSize:25
                    font.bold:true
                    color:"#263A63"
                }
                Rectangle{
                    Layout.fillWidth:true
                    Layout.preferredHeight:110
                    radius:15
                    color:"white"
                    // border.color:"#263A63"
                    // border.width:5
                    ColumnLayout{
                        anchors.fill:parent
                        anchors.margins:15
                        spacing:10
                        Label{
                            text:"Embedded C"
                            font.pixelSize:18
                            font.bold:true
                            color:"black"
                        }
                        ProgressBar{
                            Layout.fillWidth:true
                            from:0
                            to:100
                            value:90
                            }
                        Label{
                            text:"Progress: 90%"
                            font.pixelSize:15
                            color:"black"
                        }
                    }
                }

                Rectangle{
                    Layout.fillWidth:true
                    Layout.preferredHeight:110
                    radius:15
                    color:"white"
                    // border.color:"#263A63"
                    // border.width:5
                    ColumnLayout{
                        anchors.fill:parent
                        anchors.margins:15
                        spacing:10
                        Label{
                            text:"Data Structures and Algorithms"
                            font.pixelSize:18
                            font.bold:true
                            color:"black"
                        }
                        ProgressBar{
                            Layout.fillWidth:true
                            from:0
                            to:100
                            value:60
                            }
                        Label{
                            text:"Progress: 60%"
                            font.pixelSize:15
                            color:"black"
                        }
                    }
                }

                Rectangle{
                    Layout.fillWidth:true
                    Layout.preferredHeight:110
                    radius:15
                    color:"white"
                    // border.color:"#263A63"
                    // border.width:5
                    ColumnLayout{
                        anchors.fill:parent
                        anchors.margins:15
                        spacing:10
                        Label{
                            text:"Qt Framework"
                            font.pixelSize:18
                            font.bold:true
                            color:"black"
                        }
                        ProgressBar{
                            Layout.fillWidth:true
                            from:0
                            to:100
                            value:30
                            }
                        Label{
                            text:"Progress: 30%"
                            font.pixelSize:15
                            color:"black"
                        }
                    }
                }

            }
        }

        Page{
            background:Rectangle{
                color:"#F3F5F9"
            }
            ColumnLayout{
                anchors.centerIn:parent
                spacing:20
                Label{
                    text:"MY Profile"
                    font.pixelSize:28
                    font.bold:true
                    color:"#263A63"
                    Layout.alignment:Qt.AlignHCenter
                }
                Rectangle{
                    Layout.preferredWidth:100
                    Layout.preferredHeight:100
                    radius:50
                    color:"#263A63"
                    Layout.alignment:Qt.AlignHCenter
                    Label{
                        anchors.centerIn:parent
                        text:"AO"
                        color:"white"
                        font.pixelSize:35
                    }
                }
                Label{
                    text:"Ahmed Osama"
                    font.pixelSize:25
                    font.bold:true
                    Layout.alignment:Qt.AlignHCenter
                }
                Label{
                    text:"ahmedosama@iti.com"
                    color:"#777777"
                    font.pixelSize:18
                    Layout.alignment:Qt.AlignHCenter
                }
                Button{
                    text:"Edit Profile"
                    Layout.alignment:Qt.AlignHCenter
                }
                Button{
                    text:"My Certificates"
                    Layout.alignment:Qt.AlignHCenter
                }
            }
        }
    }

    PageIndicator{
        anchors.bottom:swipeView.bottom
        anchors.horizontalCenter:parent.horizontalCenter
        currentIndex:swipeView.currentIndex
        count:swipeView.count
    }
}
